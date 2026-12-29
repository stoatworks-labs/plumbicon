#include "EglContext.h"

#include <EGL/eglext.h>
#include <GL/glew.h>

#include <cstdio>
#include <string>
#include <vector>

void EglContext::reset()
{
	if( display == EGL_NO_DISPLAY )
		return;
	eglMakeCurrent( display, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT );
	if( context != EGL_NO_CONTEXT )
		eglDestroyContext( display, context );
	if( surface != EGL_NO_SURFACE )
		eglDestroySurface( display, surface );
	eglTerminate( display );
	display = EGL_NO_DISPLAY;
	context = EGL_NO_CONTEXT;
	surface = EGL_NO_SURFACE;
}

bool EglContext::makeCurrent( EGLDisplay deviceDisplay )
{
	if( deviceDisplay == EGL_NO_DISPLAY || !eglInitialize( deviceDisplay, nullptr, nullptr ) )
		return false;
	display = deviceDisplay;
	const EGLint attributes[] = {
		EGL_SURFACE_TYPE, EGL_PBUFFER_BIT, EGL_RENDERABLE_TYPE, EGL_OPENGL_BIT,
		EGL_RED_SIZE, 8, EGL_GREEN_SIZE, 8, EGL_BLUE_SIZE, 8, EGL_NONE
	};
	EGLConfig config;
	EGLint count = 0;
	if( !eglBindAPI( EGL_OPENGL_API ) || !eglChooseConfig( display, attributes, &config, 1, &count ) || !count )
		return false;

	//All drawing is to FBOs. A tiny pbuffer works even without surfaceless contexts.
	const EGLint size[] = { EGL_WIDTH, 1, EGL_HEIGHT, 1, EGL_NONE };
	surface = eglCreatePbufferSurface( display, config, size );
	const EGLint profile[] = {
		EGL_CONTEXT_MAJOR_VERSION, 4, EGL_CONTEXT_MINOR_VERSION, 1,
		EGL_CONTEXT_OPENGL_PROFILE_MASK, EGL_CONTEXT_OPENGL_CORE_PROFILE_BIT, EGL_NONE
	};
	context = eglCreateContext( display, config, EGL_NO_CONTEXT, profile );
	if( surface == EGL_NO_SURFACE || context == EGL_NO_CONTEXT ||
	    !eglMakeCurrent( display, surface, surface, context ) )
		return false;

	//Distribution GLEW may probe GLX *after* it has loaded the GL entry points.
	glewExperimental = GL_TRUE;
	const GLenum status = glewInit();
	return ( status == GLEW_OK || status == GLEW_ERROR_NO_GLX_DISPLAY ) && GLEW_VERSION_4_1;
}

bool EglContext::create( bool requireHardware )
{
	auto devices = reinterpret_cast< PFNEGLQUERYDEVICESEXTPROC >( eglGetProcAddress( "eglQueryDevicesEXT" ) );
	auto query = reinterpret_cast< PFNEGLQUERYDEVICESTRINGEXTPROC >( eglGetProcAddress( "eglQueryDeviceStringEXT" ) );
	auto platform = reinterpret_cast< PFNEGLGETPLATFORMDISPLAYEXTPROC >( eglGetProcAddress( "eglGetPlatformDisplayEXT" ) );
	EGLint count = 0;
	if( !devices || !query || !platform || !devices( 0, nullptr, &count ) || !count )
		return false;
	std::vector< EGLDeviceEXT > list( count );
	if( !devices( count, list.data(), &count ) )
		return false;

	//Prefer a device backed by a DRM node. Some drivers expose only a CUDA device.
	for( int pass = 0; pass < ( requireHardware ? 1 : 2 ); ++pass )
	{
		for( int i = 0; i < count; ++i )
		{
			const char* extensions = query( list[ i ], EGL_EXTENSIONS );
			const std::string caps = extensions ? extensions : "";
			const bool hardware = caps.find( "EGL_MESA_device_software" ) == std::string::npos &&
			                      ( caps.find( "EGL_EXT_device_drm" ) != std::string::npos ||
			                        caps.find( "EGL_NV_device_cuda" ) != std::string::npos );
			if( hardware != ( pass == 0 ) )
				continue;
			if( makeCurrent( platform( EGL_PLATFORM_DEVICE_EXT, list[ i ], nullptr ) ) )
			{
				const char* rendererName = reinterpret_cast< const char* >( glGetString( GL_RENDERER ) );
				const std::string renderer( rendererName ? rendererName : "" );
				std::fprintf( stderr, "OpenGL: %s | %s | %s\n", glGetString( GL_VENDOR ),
				              renderer.c_str(), glGetString( GL_VERSION ) );
				if( !requireHardware || ( renderer.find( "llvmpipe" ) == std::string::npos &&
				                          renderer.find( "softpipe" ) == std::string::npos &&
				                          renderer.find( "Software" ) == std::string::npos ) )
					return true;
			}
			reset();
		}
	}
	if( requireHardware )
		std::fprintf( stderr, "No verified hardware EGL device with OpenGL 4.1\n" );
	return false;
}
