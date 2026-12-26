# Shader code

The GLSL versions were run in a three.js preview. The HLSL notes are for Unreal's Custom node and were written from the same maths. Check them in the editor before relying on them.

## Soft rays and shockwave

`uv.x` runs across the shaft (0.5 is the middle) and `uv.y` from the source outward. Additive, both sides, no depth writing.

```glsl
varying vec2 vUv; uniform vec3 colour; uniform float strength;
void main() {
  float middle = sin(vUv.x * 3.14159);
  float shape = middle * middle * pow(1.0 - vUv.y, 1.6) * smoothstep(0.0, 0.14, vUv.y);
  gl_FragColor = vec4(colour * strength * shape, 1.0);
}
```

A cone uses the same shader with `uv.x` fixed at 0.5.

## Ground with slope colour and haze

```glsl
vec3 paint = mix(steepColour, flatColour, smoothstep(0.5, 0.92, normal.y)) * texture2D(rock, vUv).r * 2.0;
float haze = pow(clamp((distance - near) / (far - near), 0.0, 1.0), 0.75);
gl_FragColor = vec4(mix(paint * light, hazeColour, haze), 1.0);
```

In Unreal, up is Z, so use `normal.z`. Put `paint * (1 - haze)` in Base Color and `hazeColour * haze` in Emissive.

## Interior mapping

`vUv`: one unit is one room, with v growing downward. `eye`: the unit vector from the surface to the camera, measured along (window right, window down, outward). `ratio`: room width divided by room height. Rooms are as deep as they are wide.

```glsl
float hash(vec2 p) { return fract(sin(dot(p, vec2(12.9898, 78.233))) * 43758.5453); }
void main() {
  vec2 room = floor(vUv), f = fract(vUv);
  vec3 d = vec3(-eye.x, -eye.y * ratio, max(eye.z, 0.02));
  d.xy += vec2(lessThan(abs(d.xy), vec2(1e-4))) * 1e-4;
  vec3 p = vec3(f, 0.0);
  vec3 t = (step(vec3(0.0), d) - p) / d;          // Distance to each wall ahead.
  float reach = min(t.x, min(t.y, t.z));
  vec3 hit = p + d * reach;
  float a = hash(room), b = hash(room + 7.3);
  vec3 lamp = mix(vec3(1.0, 0.62, 0.28), vec3(0.45, 0.75, 1.0), step(0.72, b));
  float shade = reach == t.z ? 0.75 : reach == t.x ? 0.5 : (d.y > 0.0 ? 0.28 : 1.5); // Back, side, floor, ceiling.
  shade *= 1.15 - 0.65 * hit.z;
  float near = 0.35 + 0.3 * b; vec3 g = p + d * (near / d.z);                        // A desk part of the way in.
  if (near / d.z < reach && g.y > 0.62 && abs(g.x - (0.25 + 0.5 * a)) < 0.24) shade *= 0.16;
  float glass = step(0.05, f.x) * step(f.x, 0.95) * step(0.09, f.y) * step(f.y, 0.91);
  gl_FragColor = vec4(lamp * shade * (step(0.45, a) * 0.95 + 0.03) * glass + vec3(0.012, 0.016, 0.022), 1.0);
}
```

Unreal: feed `eye` from Camera Vector through a Transform node (World to Tangent), and give window walls tangents that point along +u. Replace `fract`, `mix` and `vec` with `frac`, `lerp` and `float`. If rooms slide the wrong way, flip the sign of `eye.x` or `eye.y`.

## Ship made of light (cloak, ghost, hologram)

```glsl
float edge = 1.0 - abs(dot(normalize(normal), normalize(toCamera)));
gl_FragColor = vec4(colour * (0.12 + pow(edge, 1.6) * 1.5) * strength, 1.0);
```

## Three.js facts that cost time

- A custom shader needs `#include <tonemapping_fragment>` and `#include <colorspace_fragment>` at the end to match the other materials.
- `renderer.setClearColor(0, 0)` with `alpha: true` gives a transparent background, useful for cutting out portraits.

## Unreal Python: a Custom node

```python
node = lib.create_material_expression(material, unreal.MaterialExpressionCustom, x, y)
pin = unreal.CustomInput(); pin.set_editor_property("input_name", "UV")
node.set_editor_property("inputs", [pin])
node.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT3)
node.set_editor_property("code", "return float3(UV, 0);")
```

If a generated see-through material is missing, skip drawing that object. Its fallback is a solid grey sheet across the view.
