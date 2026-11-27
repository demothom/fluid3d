#version 400
uniform sampler2D tex;

in vec3 texCoord;
//in vec3 rayDir;

layout (location = 0) out vec4 fragColor;

void main(void)
{
//    vec3 r = normalize(rayDir);

//    float c = 0.0f;
//    float a = 0.0f;
//    vec4 ctmp;
//    vec3 tc = vec3(texCoord.stp);

//    float maxTexCoord = 0.0;
//    float minTexCoord = 1.0;

//    while(/*a < 1.0 && */maxTexCoord < 1.0 && minTexCoord > 0.0) {

//        ctmp = abs(texture(tex, tc));
//        c = max(ctmp.a, c);

//        tc += r * 1.0 / 256.0;
//        maxTexCoord = max(tc.x, max(tc.y, tc.z));
//        minTexCoord = min(tc.x, min(tc.y, tc.z));
//    }

//    FragColor = (mix(vec4(-3,-1.41,0, -0.4), vec4(1.,1.,1.41, 1.41), c/1));//vec4(c, c, c, a);
    fragColor = texture(tex, texCoord.st);
}
