#pragma once

namespace redbound {

class SceneTarget {
public:
	SceneTarget() : m_fbo(0), m_texture(0), m_depth(0), m_program(0), m_buffer(0), m_width(0), m_height(0), m_position(-1), m_sampler(-1), m_failed(false) {}
	~SceneTarget();
	bool begin(int width, int height);
	void end(int screenWidth, int screenHeight);
	unsigned framebuffer() const { return m_fbo; }

private:
	void release();
	unsigned m_fbo, m_texture, m_depth, m_program, m_buffer;
	int m_width, m_height, m_position, m_sampler;
	bool m_failed;
};

}
