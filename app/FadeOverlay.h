#pragma once
#include <GLES2/gl2.h>

namespace redbound {

class FadeOverlay {
public:
	FadeOverlay() : m_program(0), m_color(-1) {}
	void draw(float amount, bool white);
private:
	GLuint m_program;
	GLint m_color;
	void init();
};

}
