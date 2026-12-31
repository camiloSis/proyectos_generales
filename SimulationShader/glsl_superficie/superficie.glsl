float altitude(vec2 xy){
    float x = xy.x;
    float y = xy.y;
    // Just a random function :
    return 0.3*sin(5.*x + iTime)*cos(5.*y);
}

void mainImage( out vec4 fragColor, in vec2 fragCoord )
{

    float tilt = min(max(-(iMouse.y-iResolution.y*.5)/iResolution.x*10.,-1.),1.);
    float pan = (iMouse.x-iResolution.x*.5)/iResolution.x*10.;
    float dist = 10.;
    float zoom = 6.;
    vec3 radial = vec3(-cos(tilt)*sin(pan),-cos(tilt)*cos(pan),sin(tilt));
    vec3 horiz = vec3(cos(pan),-sin(pan),0);
    vec3 vert = vec3(sin(tilt)*sin(pan),sin(tilt)*cos(pan),cos(tilt));
    vec3 camera = radial*dist;

    float ambient = .2;
    float diffuse = .7;
    float specular = .2;
    float shine = 20.;
    vec3 lightVector = normalize(vec3(1.,.5,.7));

    vec2 uv = (fragCoord/iResolution.xy-.5)*2.*(iResolution.xy/iResolution.x);
    vec3 ray = -radial*zoom + uv.x*horiz + uv.y*vert;

    int steps = 1000;
    int intersect = 0;
    bool above = (camera.z > altitude(camera.xy));
    vec3 color = vec3(0,0,0);

    vec3 xAxis = vec3(cos(pan),-sin(pan),0);
    vec3 yAxis = vec3(sin(pan),cos(pan),0);
    float side = 2.;

    for(int n=0; n<=steps; n++){
        float y = (-1.+2.*float(n)/float(steps))*.75*side;
        float epsilon = 2./float(steps)*.75*side;

        float lambda = (y-dot(camera,yAxis))/dot(ray,yAxis);
        float x = dot(camera,xAxis)+lambda*dot(ray,xAxis);
        float z = camera.z+lambda*ray.z;

        vec2 flatRay = normalize(ray.xy);
        vec2 posXY = (x*xAxis+y*yAxis).xy;
        vec3 pos = vec3(posXY,z);
        float zSurface = altitude(posXY);

        if(pos.x > -side*.5 && pos.x < side*.5 && pos.y > -side*.5 && pos.y < side*.5){
            if((pos.z < zSurface && above == true) || (pos.z > zSurface && above == false)){

                intersect = 1;

                float dx = (altitude(posXY+vec2(epsilon,0))-zSurface)/epsilon;
                float dy = (altitude(posXY+vec2(0,epsilon))-zSurface)/epsilon;
                vec3 normal = normalize(vec3(-dx,-dy,1))*(float(above)*2.-1.);

                vec3 reflectionVec = 2.*dot(normal,lightVector)*normal-lightVector;
                color += ambient; // Ambient
                color += max(0.,dot(normal,lightVector))*diffuse; // Diffuse
                color += pow(max(0.,dot(reflectionVec,normalize(-ray))),shine)*specular; // Specular
                break;

            }
        }

        above = (pos.z > zSurface);
    }

    vec3 col = float(intersect)*color;
    fragColor = vec4(col,1.0);
}