// Doğan'ın #132'deki CC0 Quaternius modellerini Unreal'ın açabileceği glb'ye çevirir:
// meshopt ve quantization açılır, WebP dokular PNG olur, seçilen kit ve 14 animasyon tek dosyada birleşir.
import { NodeIO } from '@gltf-transform/core';
import { ALL_EXTENSIONS } from '@gltf-transform/extensions';
import { dequantize, prune, textureCompress } from '@gltf-transform/functions';
import { MeshoptDecoder } from 'meshoptimizer';
import sharp from 'sharp';
await MeshoptDecoder.ready;
const io = new NodeIO().registerExtensions(ALL_EXTENSIONS).registerDependencies({ 'meshopt.decoder': MeshoptDecoder });
const OPTIONAL = ['Hair_SimpleParted', 'Hair_Buzzed', 'Hair_Beard', 'Hair_Long', 'Hair_Buns', 'Hood'];
const altlar = (n) => [n, ...n.listChildren().flatMap(altlar)];

async function kit(kitAdi, giy, cikti) {
  const doc = await io.read('girdi/characters.glb');
  const anim = await io.read('girdi/animations.glb');
  const root = doc.getRoot();
  const sahne = root.listScenes()[0];
  for (const n of sahne.listChildren()) if (n.getName() !== kitAdi) { sahne.removeChild(n); altlar(n).forEach((x) => x.dispose()); }
  const kitNode = sahne.listChildren()[0];
  for (const n of altlar(kitNode)) if (OPTIONAL.includes(n.getName()) && !giy.includes(n.getName())) { n.detach?.(); altlar(n).forEach((x) => x.dispose()); }
  const adla = new Map(altlar(kitNode).map((n) => [n.getName(), n]));
  const buf = root.listBuffers()[0];
  for (const a of anim.getRoot().listAnimations()) {
    const yeni = doc.createAnimation(a.getName());
    for (const k of a.listChannels()) {
      const hedef = adla.get(k.getTargetNode()?.getName());
      if (!hedef) continue;
      const s = k.getSampler();
      const giris = doc.createAccessor().setType(s.getInput().getType()).setArray(s.getInput().getArray().slice()).setBuffer(buf);
      const cikis = doc.createAccessor().setType(s.getOutput().getType()).setArray(s.getOutput().getArray().slice()).setBuffer(buf)
        .setNormalized(s.getOutput().getNormalized());
      const ornek = doc.createAnimationSampler().setInput(giris).setOutput(cikis).setInterpolation(s.getInterpolation());
      yeni.addSampler(ornek).addChannel(doc.createAnimationChannel().setTargetNode(hedef).setTargetPath(k.getTargetPath()).setSampler(ornek));
    }
  }
  await doc.transform(dequantize(), textureCompress({ encoder: sharp, targetFormat: 'png' }), prune());
  for (const e of root.listExtensionsUsed()) if (['EXT_meshopt_compression', 'EXT_texture_webp', 'KHR_mesh_quantization'].includes(e.extensionName)) e.dispose();
  await io.write(cikti, doc);
  console.log(cikti, 'mesh:', root.listMeshes().length, 'anim:', root.listAnimations().length, 'doku:', root.listTextures().map((t) => t.getMimeType()).join(','),
    'ext:', root.listExtensionsUsed().map((e) => e.extensionName).join(','));
}
// Kullanım: node glb_cevir.mjs <kit> <giyilecekler,virgülle> <çıktı.glb>
const [kitAdi = 'man_peasant', giy = 'Hair_Beard', cikti = 'cikti/kawa.glb'] = process.argv.slice(2);
await kit(kitAdi, giy ? giy.split(',') : [], cikti);
