#version 310 es
precision highp float; in vec2 uv; uniform float side; layout(location = 0) out vec4 o;       // the film studio the metal mirrors, painted once into the six sides of a cube
float lamp(vec3 r, vec3 d, vec3 u, vec2 s, float soft) { float z = dot(r, d); if (z <= 0.) return 0.; vec3 v = cross(d, u); vec2 q = abs(vec2(dot(r, v), dot(r, cross(v, d)))/z)-s; return smoothstep(soft, -soft, q.x)*smoothstep(soft, -soft, q.y); }
float strip(float x, float m, float w, float e) { return smoothstep(w+e, w-e, abs(x-m)); }
void main() {
    vec2 q = uv*2.-1.; int i = int(side+.5); vec3 r = normalize(i == 0 ? vec3(1, -q.y, -q.x) : i == 1 ? vec3(-1, -q.y, q.x) : i == 2 ? vec3(q.x, 1, q.y) : i == 3 ? vec3(q.x, -1, -q.y) : i == 4 ? vec3(q.x, -q.y, 1) : vec3(-q.x, -q.y, -1));
    vec3 c = mix(vec3(.010, .013, .018), vec3(.055, .070, .09), smoothstep(-.3, 1., r.y));
    c += vec3(1., .97, .92)*2.5*lamp(r, vec3(-.32, .82, .475), vec3(1, 0, 0), vec2(.34, .85), .08);                            // big soft lamp above
    c += vec3(.50, .78, 1.)*2.6*lamp(r, vec3(-.905, .10, .413), vec3(0, 1, 0), vec2(.16, 1.1), .05)+vec3(1., .66, .38)*1.9*lamp(r, vec3(.93, .12, .347), vec3(0, 1, 0), vec2(.12, 1.), .05);       // cold from the left, warm from the right
    c += vec3(.80, .90, 1.)*1.45*smoothstep(.10, .26, r.y)*smoothstep(.62, .34, r.y)*smoothstep(.1, -.5, r.z)*(.75+.25*sin(r.x*7.+2.));      // behind: the tops shine
    if (r.z > 0.) { float x = r.x/r.z, y = r.y/r.z, v = smoothstep(-.66, -.14, y)*(1.-.70*smoothstep(.16, .50, y));      // where the camera stands: key lamp, a wide dim one, thin edge lights
        c += v*(vec3(1., .985, .96)*2.5*strip(x, -.27, .062, .03)+vec3(.62, .74, .86)*.27*strip(x, .20, .26, .12)+vec3(1., .80, .58)*1.5*strip(x, .70, .035, .02)+vec3(.55, .78, .90)*.7*strip(x, -.84, .05, .03)); }
    o = vec4(c, 1.);
}
