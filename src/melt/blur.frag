#version 310 es
precision mediump float; in highp vec2 uv; uniform sampler2D S; uniform highp vec2 d; uniform float first, k; layout(location = 0) out vec4 o;      // smaller, or larger again, with a soft edge
void main() { vec3 c = texture(S, uv).rgb*4.+texture(S, uv+d).rgb+texture(S, uv-d).rgb+texture(S, uv+vec2(d.x, -d.y)).rgb+texture(S, uv+vec2(-d.x, d.y)).rgb; c *= .125; if (first > .5) { float l = max(c.r, max(c.g, c.b)); c *= smoothstep(2.2, 4.5, l); } o = vec4(c*k, 1.); }
