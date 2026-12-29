#pragma once

#include <EGL/egl.h>

class EglContext
{
public:
	EglContext() = default;
	EglContext( const EglContext& ) = delete;
	EglContext& operator=( const EglContext& ) = delete;
	~EglContext() { reset(); }

	bool create( bool requireHardware );

private:
	bool makeCurrent( EGLDisplay deviceDisplay );
	void reset();

	EGLDisplay display = EGL_NO_DISPLAY;
	EGLContext context = EGL_NO_CONTEXT;
	EGLSurface surface = EGL_NO_SURFACE;
};
