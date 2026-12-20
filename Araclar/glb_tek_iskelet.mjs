// Bütün parçaları iskeletin dinlenme duruşuna yeniden bağlar: her parçanın tepe noktaları o duruştaki
// dünya konumuna taşınır ve hepsi aynı ters bağlama matrislerini (IBM) kullanır. Unreal tek iskelet görür.
import { NodeIO } from '@gltf-transform/core';
import { ALL_EXTENSIONS } from '@gltf-transform/extensions';
import { prune } from '@gltf-transform/functions';
const io = new NodeIO().registerExtensions(ALL_EXTENSIONS);
const [girdi, cikti] = process.argv.slice(2);
const doc = await io.read(girdi);
const r = doc.getRoot();
const mul = (a, b) => { const o = new Array(16).fill(0); for (let c = 0; c < 4; c++) for (let rr = 0; rr < 4; rr++) for (let k = 0; k < 4; k++) o[c * 4 + rr] += a[k * 4 + rr] * b[c * 4 + k]; return o; };
const inv = (m) => { // genel 4x4 ters
  const a = m, o = new Array(16);
  const b00=a[0]*a[5]-a[1]*a[4], b01=a[0]*a[6]-a[2]*a[4], b02=a[0]*a[7]-a[3]*a[4], b03=a[1]*a[6]-a[2]*a[5], b04=a[1]*a[7]-a[3]*a[5], b05=a[2]*a[7]-a[3]*a[6];
  const b06=a[8]*a[13]-a[9]*a[12], b07=a[8]*a[14]-a[10]*a[12], b08=a[8]*a[15]-a[11]*a[12], b09=a[9]*a[14]-a[10]*a[13], b10=a[9]*a[15]-a[11]*a[13], b11=a[10]*a[15]-a[11]*a[14];
  const d = 1 / (b00*b11-b01*b10+b02*b09+b03*b08-b04*b07+b05*b06);
  o[0]=(a[5]*b11-a[6]*b10+a[7]*b09)*d; o[1]=(a[2]*b10-a[1]*b11-a[3]*b09)*d; o[2]=(a[13]*b05-a[14]*b04+a[15]*b03)*d; o[3]=(a[10]*b04-a[9]*b05-a[11]*b03)*d;
  o[4]=(a[6]*b08-a[4]*b11-a[7]*b07)*d; o[5]=(a[0]*b11-a[2]*b08+a[3]*b07)*d; o[6]=(a[14]*b02-a[12]*b05-a[15]*b01)*d; o[7]=(a[8]*b05-a[10]*b02+a[11]*b01)*d;
  o[8]=(a[4]*b10-a[5]*b08+a[7]*b06)*d; o[9]=(a[1]*b08-a[0]*b10-a[3]*b06)*d; o[10]=(a[12]*b04-a[13]*b02+a[15]*b00)*d; o[11]=(a[9]*b02-a[8]*b04-a[11]*b00)*d;
  o[12]=(a[5]*b07-a[4]*b09-a[6]*b06)*d; o[13]=(a[0]*b09-a[1]*b07+a[2]*b06)*d; o[14]=(a[13]*b01-a[12]*b03-a[14]*b00)*d; o[15]=(a[8]*b03-a[9]*b01+a[10]*b00)*d;
  return o;
};
const skins = r.listSkins();
const eklem = skins[0].listJoints();
const dinlenme = eklem.map((j) => j.getWorldMatrix());
const yeniIBM = dinlenme.map(inv);
for (const s of skins) {
  const ibm = s.getInverseBindMatrices().getArray();
  const D = eklem.map((_, j) => mul(dinlenme[j], Array.from(ibm.slice(j * 16, j * 16 + 16))));
  for (const n of r.listNodes().filter((n) => n.getSkin() === s)) {
    for (const p of n.getMesh().listPrimitives()) {
      const pos = p.getAttribute('POSITION'), nor = p.getAttribute('NORMAL'), J = p.getAttribute('JOINTS_0'), W = p.getAttribute('WEIGHTS_0');
      const P = pos.getArray().slice(), N = nor ? nor.getArray().slice() : null;
      for (let v = 0; v < pos.getCount(); v++) {
        const j = J.getElement(v, []), w = W.getElement(v, []);
        let x = 0, y = 0, z = 0, nx = 0, ny = 0, nz = 0;
        const px = P[v*3], py = P[v*3+1], pz = P[v*3+2];
        for (let k = 0; k < 4; k++) { if (!w[k]) continue; const m = D[j[k]];
          x += w[k] * (m[0]*px + m[4]*py + m[8]*pz + m[12]); y += w[k] * (m[1]*px + m[5]*py + m[9]*pz + m[13]); z += w[k] * (m[2]*px + m[6]*py + m[10]*pz + m[14]);
          if (N) { const a = N[v*3], b = N[v*3+1], c = N[v*3+2]; nx += w[k]*(m[0]*a+m[4]*b+m[8]*c); ny += w[k]*(m[1]*a+m[5]*b+m[9]*c); nz += w[k]*(m[2]*a+m[6]*b+m[10]*c); } }
        P[v*3] = x; P[v*3+1] = y; P[v*3+2] = z;
        if (N) { const l = Math.hypot(nx, ny, nz) || 1; N[v*3] = nx/l; N[v*3+1] = ny/l; N[v*3+2] = nz/l; }
      }
      pos.setArray(P); if (N) nor.setArray(N);
    }
    n.setSkin(skins[0]);
  }
}
skins[0].getInverseBindMatrices().setArray(new Float32Array(yeniIBM.flat()));
await doc.transform(prune());
await io.write(cikti, doc);
console.log('tek iskelet:', r.listSkins().length, 'deri');
