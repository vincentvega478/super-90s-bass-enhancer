#version 310 es
precision highp float; out vec2 uv; uniform float flip; void main() { uv = vec2((gl_VertexID & 1)*2, (gl_VertexID >> 1)*2); gl_Position = vec4(uv*2.-1., 0, 1); if (flip > .5) gl_Position.y = -gl_Position.y; }
