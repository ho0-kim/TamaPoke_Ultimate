# Gráficos y paquetes de TamaPoke Ultimate

Los doce paquetes `web/sprites-*.pak` se distribuyen con el instalador. Desde la raíz del repositorio, extrae la copia local para el emulador y comprueba los sprites restaurados y sus variantes de color.

```sh
python3 tools/unpack_sd.py
python3 tools/pack_restored.py --check
python3 tools/pack_shinies.py --check
```

Para instalar con un lector de tarjetas, copia `tools/sdcard/mons` a la raíz de la microSD FAT32. Los archivos extraídos y la caché de descargas se quedan en el equipo. Las imágenes de `scenery/` son recursos del proyecto.

## Formatos binarios

Definidos en las cabeceras de cada empaquetador y parseados en `sdmon.cpp`:

- **TPK1** (`SdMon`): `"TPK1"`, `u16 w,h,frames,frameMs`, `u16 palCount`,
  `u16 pal[]` (RGB565), `u8 data[frames*w*h]` (índice de paleta, `0xFF`
  transparente).
- **TPK2** (`PmdMon`): `"TPK2"`, `u8 nActs`, `u16 palCount`, `u16 pal[]`, y por
  acción `u8 id,w,h,nFrames` + `u16 ms[nFrames]` + `u8 data[w*h*nFrames]`.
- **TPTH** (`SdThumbs`): `"TPTH"`, `u16 count`, `u32 offset[count]`, y por
  miniatura `u8 w,h,palCount` + `u16 pal[]` + `u8 data[w*h]`.

El firmware valida tamaños al cargar, así que un `.bin` truncado se rechaza sin
romper nada.

> Ver [CREDITS.md](../../CREDITS.md) sobre la procedencia y los términos de los
> sprites. Son de terceros: no redistribuir con fines comerciales.
