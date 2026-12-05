# Extreme FPS (native Android) - Phase 2

Isi: arena uji 3D, shading PBR sederhana + fog, joystick kiri, kamera kanan
(multitouch), tabrakan, batas FPS 30/45/60/90 (sesuai layar), penghitung FPS
dan memori.

Model lengan: "First Person arms" oleh DJMaesen (CC-BY-4.0), lihat CREDITS.md.

Phase 2: dua lengan skinned bertekstur (20 tulang per sisi, 5 jari x 3 ruas), lima pose
dengan transisi halus, animasi napas/diam, ayunan saat berjalan, sway kamera,
dan animasi periksa tangan. Tombol uji "Pose" dan "Periksa" di kanan atas.

Belum ada: IK, senjata, tombol aksi, shadow, audio, musuh.

Status: APK **belum pernah dikompilasi** dengan Android SDK/NDK.

## Build lewat GitHub (bisa dari HP)

1. Buat akun dan repository baru di github.com.
2. Unggah SEMUA isi folder ini ke akar repository, termasuk folder `.github`.
   Mengunggah file zip-nya saja tidak akan diekstrak otomatis. Cara yang andal di HP:
   aplikasi Termux (`unzip`, `git init`, `git add -A`, `git commit`, `git push`).
3. Buka tab Actions -> "Build APK" -> tunggu selesai.
4. Unduh artifact `ExtremeFPS-debug-apk`, ekstrak, pasang `app-debug.apk`
   (izinkan "Install unknown apps").
5. Jika gagal, salin pesan error dari log Actions.

## Build di PC

Perlu JDK 17, Android SDK 35, NDK 27.2.12479018, CMake 3.22.1, Gradle 8.11.1.
Buka di Android Studio, atau:

    gradle :app:assembleDebug

Hasil: `app/build/outputs/apk/debug/app-debug.apk`

## Tes host (Linux, tanpa Android)

    sh tests/host/run.sh

Menguji matematika, input, tabrakan, dan merender satu frame dengan Mesa
memakai header GLES tiruan minimal. Ini bukan pengganti build Android.
