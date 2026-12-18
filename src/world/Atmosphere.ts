import * as THREE from 'three';

/**
 * Height fog with in-scattering toward the sun, like Unreal's Exponential Height Fog.
 *
 * three's fog has the same density everywhere, so aerial shots wash out and the
 * mountain peaks sit in the same haze as the Dicle valley. Here the fog is dense
 * near the ground and thins with altitude (mist in the valley, crisp towers and
 * peaks), and takes on the light's colour when looking toward the sun.
 *
 * Each chapter's fogColor/fogDensity still apply: at ground level the result
 * matches the old fog; only the height and sun terms are added.
 */

/** Fog density halves every ln2 / FALLOFF ≈ 35 m of altitude. */
const FALLOFF = 0.02;
/** Fog share that remains at any altitude, so distant mountains still fade with aerial perspective. */
const MIN_HEIGHT_TERM = 0.18;
/** Upper bound for the thicker fog in hollows below wall level, such as the valley. */
const MAX_HEIGHT_TERM = 2.2;

const uniforms = {
  atmoSunDir: { value: new THREE.Vector3(0, 1, 0) },
  atmoSunColor: { value: new THREE.Color(0, 0, 0) },
};

THREE.ShaderChunk.fog_pars_vertex += /* glsl */ `
#if defined( USE_FOG ) && defined( ATMOSPHERE )
  varying vec3 vFogWorld;
#endif
`;

THREE.ShaderChunk.fog_vertex += /* glsl */ `
#if defined( USE_FOG ) && defined( ATMOSPHERE )
  // View to world space: the camera rotation is orthonormal, so its inverse is its transpose
  vFogWorld = cameraPosition + transpose( mat3( viewMatrix ) ) * mvPosition.xyz;
#endif
`;

THREE.ShaderChunk.fog_pars_fragment += /* glsl */ `
#if defined( USE_FOG ) && defined( ATMOSPHERE )
  varying vec3 vFogWorld;
  uniform vec3 atmoSunDir;
  uniform vec3 atmoSunColor;
#endif
`;

const original = THREE.ShaderChunk.fog_fragment;
THREE.ShaderChunk.fog_fragment = /* glsl */ `
#if defined( USE_FOG ) && defined( ATMOSPHERE ) && defined( FOG_EXP2 )
  {
    vec3 ray = vFogWorld - cameraPosition;
    // Mean density along the ray: closed form of the integral of exp(-k*h)
    float h0 = cameraPosition.y;
    float h1 = vFogWorld.y;
    float dh = h1 - h0;
    float e0 = exp( -${FALLOFF.toFixed(4)} * h0 );
    float heightTerm = abs( dh ) > 0.5
      ? ( e0 - exp( -${FALLOFF.toFixed(4)} * h1 ) ) / ( ${FALLOFF.toFixed(4)} * dh )
      : e0;
    heightTerm = clamp( heightTerm, ${MIN_HEIGHT_TERM.toFixed(2)}, ${MAX_HEIGHT_TERM.toFixed(2)} );
    float fogFactor = 1.0 - exp( - fogDensity * fogDensity * vFogDepth * vFogDepth * heightTerm );
    float sun = pow( max( dot( normalize( ray ), atmoSunDir ), 0.0 ), 6.0 );
    gl_FragColor.rgb = mix( gl_FragColor.rgb, fogColor + atmoSunColor * sun, fogFactor );
  }
#else
${original}
#endif
`;

const patched = new WeakSet<THREE.Material>();

function patch(m: THREE.Material): void {
  if (patched.has(m) || !(m as THREE.MeshStandardMaterial).fog || (m as THREE.ShaderMaterial).isShaderMaterial) return;
  patched.add(m);
  m.defines = { ...m.defines, ATMOSPHERE: '' };
  const prev = m.onBeforeCompile;
  m.onBeforeCompile = (shader, renderer) => {
    prev.call(m, shader, renderer);
    Object.assign(shader.uniforms, uniforms);
  };
  m.needsUpdate = true;
}

/** Applies height fog to fogged materials under root. Call again for objects added later. */
export function applyAtmosphere(root: THREE.Object3D): void {
  root.traverse((o) => {
    const m = (o as THREE.Mesh).material;
    if (!m) return;
    (Array.isArray(m) ? m : [m]).forEach(patch);
  });
}

/** Sun (moon at night) direction and scattered light colour; SkySystem updates it every frame. */
export function updateAtmosphere(dir: THREE.Vector3, color: THREE.Color, strength: number): void {
  uniforms.atmoSunDir.value.copy(dir);
  uniforms.atmoSunColor.value.copy(color).multiplyScalar(strength);
}
