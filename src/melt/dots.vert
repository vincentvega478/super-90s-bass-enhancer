#version 310 es
precision highp float; layout(location = 0) in vec4 a; layout(location = 1) in vec4 b; layout(location = 2) in vec4 k;      // two ends of the streak, half width, kind; colour, seen
uniform vec3 C; uniform vec2 win; uniform float low, px; out vec2 e; out vec3 col; flat out float kind; flat out float len; flat out float hot;
vec3 flat3(vec3 p) { float s = C.z/(C.z-p.z); return vec3(C.xy+(p.xy-C.xy)*s, s); }
void main() {
    vec2 q = vec2(gl_VertexID & 1, gl_VertexID >> 1)*2.-1.; vec3 p0 = flat3(a.xyz), p1 = flat3(vec3(a.w, b.xy)); float w = max(b.z*p1.z, px*.75); vec2 d = p1.xy-p0.xy; float l = length(d); d = l > .001 ? d/l : vec2(1, 0);
    vec2 v = q.x < 0. ? p0.xy-d*w : p1.xy+d*w; v += vec2(-d.y, d.x)*q.y*w; e = vec2(q.x < 0. ? -1. : l/w+1., q.y); len = l/w; col = k.rgb*min(1., b.z*p1.z/(px*.75)); hot = k.a; kind = b.w; v.y -= low; gl_Position = vec4(v/win*2.-1., 0, 1);
}
