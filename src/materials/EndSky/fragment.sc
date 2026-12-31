#ifndef INSTANCING
$input v_texcoord0, v_posTime
#endif

#include <bgfx_shader.sh>

#ifndef INSTANCING
  #include <newb/main.sh>

  SAMPLER2D_AUTOREG(s_SkyTexture);
#endif

void main() {
  #ifndef INSTANCING
    vec4 diffuse = texture2D(s_SkyTexture, v_texcoord0);

    vec3 color = renderEndSky(getEndHorizonCol(), getEndZenithCol(), normalize(v_posTime.xyz), v_posTime.w);
    color += 2.8*diffuse.rgb; // stars

    // black hole (murah: tanpa tekstur tambahan)
    vec3 dir = normalize(v_posTime.xyz);
    vec3 bhDir = normalize(vec3(0.3, 0.55, 0.78));
    vec3 bhX = normalize(cross(vec3(0.0, 1.0, 0.0), bhDir));
    vec3 bhY = cross(bhDir, bhX);
    vec2 p = vec2(dot(dir, bhX), dot(dir, bhY));
    float front = step(0.0, dot(dir, bhDir));
    float r = length(p);
    float rd = length(vec2(p.x, p.y*4.0));
    float ang = atan2(p.y*4.0, p.x);
    float swirl = 0.75 + 0.25*sin(3.0*ang + 40.0*rd - 1.5*v_posTime.w);
    float disk = smoothstep(0.13, 0.2, rd)*(1.0 - smoothstep(0.2, 0.48, rd))*swirl;
    float ring = 1.0 - min(abs(r - 0.135)*45.0, 1.0);
    float hole = 1.0 - smoothstep(0.12, 0.13, r);
    color *= 1.0 - front*hole;
    color += front*ring*vec3(1.8, 1.0, 0.45);
    // piringan: bagian bawah lewat di depan lubang
    float diskVis = front*max(1.0 - hole, step(p.y, 0.0));
    color += diskVis*disk*vec3(2.2, 0.95, 0.35);

    color = colorCorrection(color);

    gl_FragColor = vec4(color, 1.0);
  #else
    gl_FragColor = vec4(0.0, 0.0, 0.0, 0.0);
  #endif
}
