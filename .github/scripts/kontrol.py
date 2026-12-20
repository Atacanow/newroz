"""CI kontrolleri: Unreal projesinin repoda bozulmadığından emin olur."""
import glob
import json
import subprocess
import sys


def git_dosyalari(*desenler):
    cikti = subprocess.run(["git", "ls-files", "-z", *desenler], capture_output=True, check=True).stdout
    return [d for d in cikti.decode("utf-8").split("\0") if d]


def json_kontrol():
    dosyalar = glob.glob("*.uproject") + glob.glob("Plugins/*/*.uplugin")
    for d in dosyalar:
        with open(d, encoding="utf-8") as f:
            json.load(f)
    print("tamam:", dosyalar or "henüz .uproject yok")
    return 0


def lfs_kontrol():
    # LFS işaretçisi küçük bir metin dosyasıdır; gerçek .uasset/.umap ise ikili veridir.
    hatali = 0
    for d in git_dosyalari("*.uasset", "*.umap"):
        with open(d, "rb") as f:
            bas = f.read(100)
        if b"git-lfs.github.com/spec" not in bas:
            print(f"::error file={d}::Bu dosya Git LFS'e eklenmemiş. 'git lfs install' çalıştırıp dosyayı yeniden ekle.")
            hatali = 1
    if not hatali:
        print("tamam: bütün Unreal varlıkları LFS'te")
    return hatali


def klasor_kontrol():
    yasak = ("Binaries/", "Intermediate/", "Saved/", "DerivedDataCache/")
    bulunan = [d for d in git_dosyalari() if d.startswith(yasak)]
    for d in bulunan[:20]:
        print(f"::error file={d}::Bu klasör her bilgisayarda yeniden oluşur, repoya eklenmemeli.")
    if not bulunan:
        print("tamam")
    return 1 if bulunan else 0


if __name__ == "__main__":
    islem = {"json": json_kontrol, "lfs": lfs_kontrol, "klasor": klasor_kontrol}[sys.argv[1]]
    sys.exit(islem())
