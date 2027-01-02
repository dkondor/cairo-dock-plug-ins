attribute vec3 position; // standard vertex positions, between [-1, 1]
attribute vec2 texcoord; // texture coordinates
uniform mat3 tr; // 2D transform for positioning the icon
uniform mat3 rot; // 3D rotation to apply first

varying vec2 texc;

void main() {
	texc = texcoord;
	
	vec3 x = rot * position;
	// apply a perspective transform ourselves, centered on the icon
	float w = 1.0 + 0.15 * (1.0 + x.z);
	x.x /= w;
	x.y /= w;
	
	gl_Position = vec4((tr * vec3(x.xy, 1.0)).xy, 0.25 * x.z - 0.5, 1.0);
}

