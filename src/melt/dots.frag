#version 310 es
precision highp float; in vec2 e; in vec3 col; flat in float kind; flat in float len; flat in float hot; layout(location = 0) out vec4 o;
void main() {
    if (kind < .5) { float x = clamp(e.x, 0., len), d = length(vec2(e.x-x, e.y)), f = smoothstep(1., .25, d)*(len > .01 ? .12+.88*pow(x/len, 1.6) : 1.); o = vec4(col*f, 0.); return; }      // a spark, it only adds light
    float x = clamp(e.x, 0., len); vec2 q = vec2(e.x-x, e.y); float d = dot(q, q); if (d > 1.) discard; vec3 n = vec3(q, sqrt(1.-d)), r = reflect(vec3(0, 0, -1), n);      // a drop of liquid metal
    vec3 c = vec3(.05, .06, .08)+vec3(1., .97, .92)*2.6*smoothstep(.55, .8, r.y)+vec3(.5, .8, 1.)*1.6*smoothstep(.12, .0, abs(r.x+.8)-.05)+vec3(.5)*smoothstep(.1, 0., abs(r.y-.1)-.05); o = vec4(mix(c*.8, col*(.55+.45*n.z), hot), smoothstep(1., .85, d));
}
