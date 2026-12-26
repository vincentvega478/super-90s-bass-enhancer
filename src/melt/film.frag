#version 310 es
precision highp float; in vec2 uv; uniform sampler2D S, G1, G2, G3, H, N; uniform float T, beam, flash, on, low, print; uniform vec2 L, win, corner, px; layout(location = 0) out vec4 o;
vec3 scene() { vec3 s = vec3(0); float w = 0.; for (int i = 0; i < 4; i++) { vec3 c = texture(S, uv+(vec2(i & 1, i >> 1)-.5)*.5*px).rgb; float k = 1./(1.+max(c.r, max(c.g, c.b))); s += c*k; w += k; } return s/w; }      // four points for one; very bright ones count less, or edges beside them would have steps
vec3 aces(vec3 x) { return clamp(x*(2.51*x+.03)/(x*(2.43*x+.59)+.14), 0., 1.); }
void main() {
    vec2 p = vec2(uv.x*win.x, uv.y*win.y+low); vec3 c = scene()+texture(G1, uv).rgb*.10+texture(G2, uv).rgb*.13+texture(G3, uv).rgb*.15;
    if (beam > 0.) {
        vec2 d = p-L; float y = abs(d.y), full = smoothstep(.2, .4, beam), in_ = d.x > 0. ? 1. : exp(d.x*.5), dust = .55+.9*texture(N, vec2(p.x*.004-T*.05, p.y*.013+T*.02)).x*texture(N, vec2(p.x*.011+T*.09, p.y*.02)).y*2.;
        c += in_*beam*(vec3(3.2, 2.1, 2.0)*exp(-y*y*mix(9., 2.2, full))+vec3(2.2, .10, .07)*(.75/(1.+y*y*.55)+.12*dust/(1.+y*y*.012))*mix(.3, 1., full));
        if (full > 0.) { float r = length(d); c += full*(.8+.6*flash)*(vec3(4., 2.8, 1.8)*exp(-r*r*.30)+vec3(1.5, .46, .17)*.55/(1.+r*r*.09)+vec3(.9, .45, .30)*exp(-y*1.5)/(1.+d.x*d.x*.004)*.8+vec3(1., .5, .3)*exp(-abs(d.x)*1.9)/(1.+d.y*d.y*.02)*.55); }
    }
    vec2 v = uv-.5; c *= 1.-.55*dot(v*vec2(.9, 1.2), v*vec2(.9, 1.2))*1.4; c = aces(c*1.05); c = pow(c, vec3(1./2.2)); c = mix(c, c*c*(3.-2.*c), .22); c += vec3(-.004, .002, .008)*(1.-c);
    c *= mix(1., .45, print*smoothstep(-2., -7., p.y));      // the numbers stand in front of the mirrored bars
    if (print > .5) { vec4 h = texture(H, vec2(uv.x, 1.-uv.y)); c = mix(c, h.rgb/max(h.a, .001), h.a*(.35+.65*on)*.92); }
    c += (fract(sin(dot(floor(gl_FragCoord.xy)+0.*61., vec2(12.9898, 78.233)))*43758.5453)-.5)*.006; 
    vec2 q = corner.y*abs(uv-.5)*win/win.x-(.5*corner.y*win/win.x-corner.x); o = vec4(c, 1.); if (corner.x > 0. && min(q.x, q.y) > 0.) o *= clamp(corner.x-length(q)+.5, 0., 1.);
}
