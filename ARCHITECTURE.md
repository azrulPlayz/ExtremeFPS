# Arsitektur Extreme FPS

## Lapisan

    Java (Activity, GLSurfaceView, HUD sentuh)
        | JNI (platform/JniBridge.cpp)
    C++ Engine (core) -> Input -> Player -> Scene -> Renderer (GLES 3.0)

Thread: UI thread hanya menulis InputSystem (mutex). Semua simulasi dan render
berjalan di GL thread. State game ada di memori CPU; resource GPU dibangun ulang
di `onSurfaceCreated` saat context hilang.

Konvensi: satuan meter, Y ke atas, kanan-tangan, yaw 0 menghadap -Z, matriks column-major.

## Modul

| Modul | Folder | Status |
|---|---|---|
| Core Engine | core/ | Phase 1 |
| Input System | input/ + HudView | Phase 1 (gerak, kamera) |
| Renderer | renderer/ | Phase 1 (dasar) |
| Player Controller | player/ | Phase 1 (jalan, tabrakan) |
| Scene | scene/ | Phase 1 (kotak) |
| Asset Manager | renderer/ArmAsset + assets/ | Awal (model lengan; GLB dikonversi saat build manual) |
| Animation System | animation/ | Phase 2 (pose, spring blend, layer prosedural) |
| IK System | ik/ | Phase 3 |
| Weapon System | weapon/ | Phase 4 |
| Physics System | physics/ | Phase 6 |
| Audio System | audio/ (AAudio) | Phase 6 |
| UI System | ui/ + Java | Phase 4-8 |
| Enemy AI | ai/ | Phase 7 |

## Sistem tangan (Phase 2 ada; IK, socket, LOD di Phase 3-4)

- Skeleton per lengan: clavicle, upperarm, forearm (+twist), hand, 5 jari x 3 tulang.
  Sekitar 20 tulang per sisi, kiri dan kanan berdiri sendiri.
- Urutan per frame: sampel klip -> blend (state machine) -> layer prosedural
  (napas, bob, sway, recoil) -> arm IK two-bone dengan pole vector siku ->
  wrist -> finger IK ke grip socket senjata -> matriks skinning (uniform array, 40 tulang).
- Pose disimpan sebagai array translasi + quaternion, dialokasikan sekali.
- Setiap senjata mendefinisikan socket: grip_right, grip_left, trigger, magazine,
  charging_handle. Tangan mengikuti socket, bukan posisi layar.
- Animation LOD: jari di luar layar diperbarui lebih jarang.

## Tahapan

1. App native + render dasar (selesai ditulis)
2. Lengan 3D + skeletal animation (selesai ditulis)
3. IK + animasi tangan prosedural
4. Sistem senjata
5. Gerak lanjutan + kamera, tata letak kontrol yang bisa diatur
6. Fisika + gameplay
7. Enemy AI
8. Grafis (shadow, normal map, bloom, SSAO, resolusi dinamis) + optimasi
9. Pengujian APK rilis

Kompilasi APK dijalankan sejak Phase 1 (CI), tidak menunggu Phase 9.
