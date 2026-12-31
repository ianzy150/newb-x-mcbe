#ifndef WAVE_H
#define WAVE_H

#include "utils.h"
#include "noise.h"

#ifdef NL_LANTERN_WAVE
void lanternWave(
  inout vec3 worldPos, vec3 cPos, vec3 bPos, vec2 bPosC, float texPosY, float rainFactor, vec2 uv1, float windStrength, highp float t
) {
  bool y6875 = bPos.y==0.6875;
  bool y5625 = bPos.y==0.5625;

  bool isLantern = ( (y6875 || y5625) && bPosC.x==0.125 ) || ( (y5625 || bPos.y==0.125) && (bPosC.x==0.1875) );
  bool isChain = bPosC.x==0.0625 && y6875;

  // fix for non-hanging lanterns waving top part (works only if texPosY is correct)
  if (y5625 && (texPosY < 0.001 || (texPosY>0.43 && texPosY<0.93))) {
    isLantern = false;
  }

  if (uv1.x > 0.6 && (isChain || isLantern)) {
    // simple wave for angle
    float phase = dot(floor(cPos), vec3_splat(0.3927));
    vec2 theta = vec2(t + phase, t*1.4 + phase);
    theta = sin(vec2(theta.x,theta.x+0.7)) + rainFactor*sin(vec2(theta.y,theta.y+0.7));
    theta *= NL_LANTERN_WAVE*windStrength;

    vec2 sinA = sin(theta);
    vec2 cosA = cos(theta);

    // apply XZ rotation
    vec3 pivotPos = vec3(0.5,1.0,0.5) - bPos;
    worldPos.x += dot(pivotPos.xy, vec2(1.0-cosA.x, -sinA.x));
    worldPos.y += dot(pivotPos, vec3(sinA.x*cosA.y, 1.0-cosA.x*cosA.y, sinA.y));
    worldPos.z += dot(pivotPos, vec3(sinA.x*sinA.y, -cosA.x*sinA.y, 1.0-cosA.y));
  }
}
#endif

#ifdef NL_EXTRA_PLANTS_WAVE
void extraPlantsFlag(inout bool shouldWave, inout bool isLeaf, vec2 uv0, bool isTop) {
  // posisi tekstur atlas vanilla 1.26.60 (64x32), tanpa texture pack tambahan
  int texN = 64*int(uv0.y*32.0) + int(uv0.x*64.0);

  // daun yang warnanya tidak ikut bioma: Azalea, Cherry, Pale Oak
  if (texN==19 ||
    texN==20 ||
    texN==21 ||
    texN==22 ||
    texN==190 ||
    texN==191 ||
    texN==824 ||
    texN==825) {
    shouldWave = true;
    isLeaf = true;
  } else if (texN==6 ||
    texN==9 ||
    texN==26 ||
    texN==37 ||
    texN==86 ||
    texN==113 ||
    texN==195 ||
    texN==339 ||
    texN==393 ||
    texN==396 ||
    texN==403 ||
    texN==638 ||
    texN==694 ||
    texN==771 ||
    texN==793 ||
    texN==795 ||
    texN==829 ||
    texN==845 ||
    texN==888 ||
    texN==891 ||
    texN==944 ||
    texN==945 ||
    texN==978 ||
    texN==1227) {
    shouldWave = isTop;
  }
}
#endif

void nlWave(
  inout vec3 worldPos, inout vec3 light, float rainFactor, vec2 uv1, vec2 lit,
  vec2 uv0, vec3 bPos, vec4 COLOR, vec3 cPos, vec3 tiledCpos, highp float t, sampler2D terrainTex,
  bool isColored, float camDist, bool isTreeLeaves
) {
  if (camDist > NL_WAVE_RANGE) {  // only wave nearby (better performance)
    return;
  }

  float waveFade = 2.0*max((camDist/NL_WAVE_RANGE) - 0.5, 0.0);
  waveFade *= waveFade;

  // texture atlas has 64x32 textures (uv0.xy division)
  float texPosY = fract(uv0.y*vec2(textureSize(terrainTex, 0)).y/16.0);

  // x and z distance from block center
  vec2 bPosC = abs(bPos.xz-0.5);
  vec2 bPosH = fract(bPos.xz*2.0);

  bool isTop = texPosY < 0.5;
  bool isPlants = COLOR.r/COLOR.g<1.9;
  bool isVines = (bPosC.x==0.453125 && bPos.z==0.0) || (bPosC.y==0.453125 && bPos.x==0.0);
  bool isFarmPlant = (bPos.y==0.9375) && (bPosC.x==0.25 ||  bPosC.y==0.25);
  bool isRedStone = COLOR.r > 0.25 && COLOR.r > 3.0*COLOR.g  && COLOR.b == 0.0;
  bool isLeafLitter = bPos.y==0.015625 && (bPosH.x+bPosH.y)==0.0;
  bool shouldWave = ((isTreeLeaves || isPlants || isVines) && isColored && !isLeafLitter) || (isFarmPlant && isTop);

  float windStrength = lit.y*(noise1D(t*0.36) + rainFactor*0.4)*(1.0-waveFade);

  // darken farm plants bottom
  light *= isFarmPlant && !isTop ? 0.7 : 1.1;
  if (isColored && !isTreeLeaves && !isLeafLitter && uv0.y>0.214 && uv0.y<0.502 && !isRedStone) {
    // make grass bottom more dark depending how deep it is
    light *= mix(isTop ? 1.2 : 1.2 - 1.2*(bPos.y>0.0 ? 1.5-bPos.y : 0.5), 1.0, waveFade);
  }

  #ifdef NL_PLANTS_WAVE
    #ifdef NL_EXTRA_PLANTS_WAVE
      extraPlantsFlag(shouldWave, isTreeLeaves, uv0, isTop);

      // Cherry dan Azalea dikenali dari warna tekstur, tidak bergantung nomor atlas
      if (!isColored && (bPos.x+bPos.y+bPos.z) < 0.001) {
        vec2 slot = vec2(64.0, 32.0);
        vec2 mid = (floor(uv0*slot) + 0.5)/slot;
        vec2 d = vec2(0.11, 0.11)/slot;
        vec4 c0 = texture2DLod(terrainTex, mid + d, 0.0);
        vec4 c1 = texture2DLod(terrainTex, mid - d, 0.0);
        vec4 c2 = texture2DLod(terrainTex, mid + vec2(d.x, -d.y), 0.0);
        vec4 c3 = texture2DLod(terrainTex, mid + vec2(-d.x, d.y), 0.0);
        vec3 c = (c0.rgb*c0.a + c1.rgb*c1.a + c2.rgb*c2.a + c3.rgb*c3.a) / max(c0.a+c1.a+c2.a+c3.a, 0.001);
        bool cherry = c.r > 0.6 && c.r > c.g*1.18 && c.b > c.g*1.04;
        bool azalea = c.g > 0.25 && c.g > c.r*1.1 && c.g > c.b*1.5;
        if (cherry || azalea) {
          shouldWave = true;
          isTreeLeaves = true;
        }
      }
    #endif

    if (shouldWave) {

      float wave = NL_PLANTS_WAVE*windStrength;

      if (isTreeLeaves) {
        wave *= 0.5;
      } else if (isVines) {
        wave *= fract(0.01+tiledCpos.y*0.5);
      } else if (isPlants && isColored && !isTop) {
        // wave the bottom of grass in opposite direction
        // depending on how deep it is to make it look almost fixed
        wave *= bPos.y > 0.0 ? bPos.y-1.0 : 0.0;
      }

      float phaseDiff = dot(cPos,vec3_splat(PI_QUART)) + fastRand(tiledCpos.xz + tiledCpos.y);
      wave *= 1.0 + mix(
        sin(t*NL_WAVE_SPEED + phaseDiff),
        sin(t*NL_WAVE_SPEED*1.5 + phaseDiff),
        rainFactor);

      //worldPos.y -= 1.0-sqrt(1.0-wave*wave);
      worldPos.xyz -= vec3(wave, wave*wave*0.5, wave);
    }
  #endif

  #ifdef NL_LANTERN_WAVE
    lanternWave(worldPos, cPos, bPos, bPosC, texPosY, rainFactor, uv1, windStrength, t);
  #endif
}

#endif
