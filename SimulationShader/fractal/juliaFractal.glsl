vec3 hsv2rgb(vec3 c){
    vec4 K = vec4(1.0, 2.0 / 3.0, 1.0 / 3.0, 3.0);
    vec3 p = abs(fract(c.xxx + K.xyz) * 6.0 - K.www);
    return c.z * mix(K.xxx, clamp(p - K.xxx, 0.0, 1.0), c.y);
}

void mainImage(out vec4 fragColor, in vec2 fragCoord) {
	vec2 uv = fragCoord.xy / iResolution.xy;
	uv -= .5;
	uv.y *= iResolution.y/iResolution.x;

	uv *= 2.5-sin(iTime*.2);

	vec2 c = vec2(sin(iTime*.2)*.15,-.6);
	vec2 z = uv;
	int steps = 100;
	int i = 0;

	while(i<steps && length(z)<10.){
		z = vec2(z.x*z.x-z.y*z.y,2.*z.x*z.y);
		z += c;
		i++;
	}

	float bw = float(i)/float(steps);
	bw = tanh(1.-bw);
	vec3 col = vec3(bw*2.,bw*1.,bw*.5);
	col = hsv2rgb(vec3(bw*5.,1.,50./length(z)));
	col *= float(i<steps);

	fragColor = vec4(col, 1.);
}