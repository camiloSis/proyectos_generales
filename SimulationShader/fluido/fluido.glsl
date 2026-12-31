// created by florian berger (flockaroo) - 2019
// License Creative Commons Attribution-NonCommercial-ShareAlike 3.0 Unported License.
// Modificado: scuv() y entorno definidos aqui; simulacion nueva en fluido_buffer.glsl

#iChannel0 "file://fluido_buffer.glsl"

#define Res     (iResolution.xy)
#define scuv(u) fract(u)          // faltaba: repite la textura en los bordes

// entorno que se refleja en el liquido (reemplaza al cubemap)
vec3 myenv(vec3 d){
    vec3 cielo = mix(vec3(.45,.35,.55), vec3(.85,.95,1.), .5 + .5*d.y);
    float luz  = pow(max(dot(d, normalize(vec3(-1.,1.,2.))), 0.), 40.);
    return cielo + luz*.6;
}

vec4  getCol(vec2 uv){ return texture(iChannel0, scuv(uv)); }
float getVal(vec2 uv){ return length(getCol(uv).xyz); }

vec2 getGrad(vec2 uv, float delta){
    vec2 d = vec2(delta, 0);
    return vec2(getVal(uv + d.xy) - getVal(uv - d.xy),
                getVal(uv + d.yx) - getVal(uv - d.yx))/delta;
}

void mainImage(out vec4 fragColor, in vec2 fragCoord){
    vec2 uv = fragCoord/Res;

    // normal a partir del gradiente
    vec3 n = normalize(vec3(-getGrad(uv, 1.4/iResolution.x)*.02, 1.));

    // reflejo del entorno
    vec2 sc  = (fragCoord - Res*.5)/Res.x;
    vec3 dir = normalize(vec3(sc, -1.));
    vec3 refl = myenv(reflect(dir, n));

    // el campo de velocidad tine el color
    vec3 col = mix(vec3(1.), getCol(uv).xyz + .5, .6);
    col *= .95 - .05*n;

    fragColor = vec4(col*refl, 1.);
}