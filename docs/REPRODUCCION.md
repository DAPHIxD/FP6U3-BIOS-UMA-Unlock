# Reproducir las huellas sin redistribuir firmware

Esta revisión sustituye las dos secuencias literales del firmware por SHA-256. No elimina las comprobaciones de compatibilidad ni amplía la lista de equipos admitidos. El firmware se obtiene localmente y se conserva en privado.

## 1. Extraer y analizar el firmware

En la investigación se utilizó AFUWIN `/O` para obtener un respaldo de 16 MiB de la FP6U3, UEFITool para extraer los cuerpos PE32 de Setup y CbsSetupDxeRN e IFR Extractor para decodificar los formularios. Obtén las herramientas de sus distribuidores autorizados, revisa su documentación y no ejecutes opciones de escritura. No subas tu ROM, NVRAM ni módulos extraídos a GitHub. Un respaldo no garantiza la recuperación.

## 2. Comprobación del formulario AMI

En UEFITool identifica Setup, extrae el cuerpo de la sección PE32 a `Setup.bin.efi` y decodifica su IFR. Busca `UMA Frame buffer Size`: FormId 0x2787, QuestionId 0xE3, VarStoreId 1, offset 0x133, valor de 32 bits. El OneOf tiene longitud 26, un Default 2048, nueve opciones (Auto a 4G) y su End. El tramo completo ocupa 127 bytes. La huella esperada es `1e02b42eac72c6d7e12291281a418919d15ff4704cd23291595373a6cf7b3be1`.

```sh
python tools/verify_local_firmware.py --setup /ruta/privada/Setup.bin.efi
```

Se comprobó esta instrucción sobre el módulo original extraído; dio una coincidencia única en offset de archivo 0x18B5A. No es un offset universal. La herramienta pública sigue exigiendo un único formulario y los nueve valores y cadenas esperados, además de comprobar esta huella antes de modificar HII en RAM.

## 3. Comprobación del getter APCB

Busca en UEFITool el GUID del protocolo APCB `7189E04E-6284-4953-A543-A31F89A1A7BF` (búsqueda de GUID o patrón hexadecimal de su representación little-endian en los cuerpos PE32 descomprimidos). Extrae el cuerpo PE32 del candidato DXE que implementa el protocolo, no el módulo CBS que solamente lo utiliza. En un desensamblador verifica la tabla de protocolo en RVA 0x7EE0, revisión 3, puntero de función en offset 0xA0 y destino RVA 0xBC4. La diferencia entre la tabla y la función es 0x731C. Examina los primeros 15 bytes del getter y calcula su SHA-256: `50831d485eefd1c799de6a49bdf07afbaeff3488d281db0fca518f7b92ac413c`.

```sh
python tools/verify_local_firmware.py --apcb /ruta/privada/ApcbDxe.efi
```

El verificador comprueba GUID, RVA, revisión, puntero estático y huella. El módulo APCB extraído exacto no quedó como archivo individual en el respaldo disponible; esta rama del verificador no pudo validarse sobre ese PE real. Puede rechazar imágenes con un layout distinto o punteros construidos dinámicamente; no elimines las condiciones para forzar una coincidencia. La revisión en ejecución conserva el control de desplazamiento relativo y la huella. Una huella coincidente es una condición necesaria, no una prueba de seguridad.

## 4. Compilación y pruebas pendientes

`sh build.sh` con Clang/LLD 17 genera los cinco EFI en `build/`. Los tres binarios CbsSync8, CbsSync16 y ExternalOpen de `bin/` son los originales probados. ApcbProbe y ExternalUMA son compilaciones nuevas: se probaron SHA-256 contra hashlib (incluidas ambas secuencias históricas), se compiló el conjunto completo y se comprobó la ausencia de las firmas literales en los dos binarios cambiados. No se han ejecutado estos dos EFI revisados en hardware. ApcbProbe ya no imprime ni consulta el campo CBS auxiliar; solo lee UMA. ExternalUMA indica ExternalOpen en lugar de UiApp.

Consulta [la investigación](INVESTIGACION.md) para el procedimiento histórico completo. No confundir las evidencias de noviembre de 2026 con validación de estos binarios revisados. La revisión debe probarse en la máquina original con una vía de recuperación independiente antes de recomendarla. Los hashes históricos permanecen en `HASHES_HISTORICOS.txt`, sin publicar los binarios históricos sustituidos.
