# Investigación técnica: UMA de 4 a 16 GiB en FP6U3

## 1. Problema y método

El menú original ofrecía Auto, 64M, 128M, 256M, 512M, 1G, 2G, 3G y 4G. El usuario quería reducir problemas gráficos percibidos en reproducción de video y multitarea. La mejora percibida tras aumentar UMA es una observación, no un diagnóstico demostrado del controlador. El proyecto se centró en cambiar la reserva de memoria sin flashear una imagen modificada.

Se extrajo la ROM de 16 777 216 bytes con AFUWIN `/O`; se inspeccionó con UEFITool, se extrajeron módulos Setup y CbsSetupDxeRN y se decodificó IFR con ifrextractor. Se compararon estados controlados de 2 y 4 GiB mediante `dmpstore -all` y respaldos ROM. Las copias completas se mantienen privadas.

## 2. Mapa específico del firmware

| Elemento | AMI | AMD CBS |
|---|---|---|
| Variable | Setup | AmdSetup |
| GUID | EC87D643-EBA4-4BB5-A1E5-3F3E36B20DA9 | 3A997502-647A-4C82-998E-52EF9486A247 |
| Tamaño | 0x146 | 0x5A8 |
| VarStoreId | 0x1 | 0x5000 |
| FormId gráfico | 0x2787 | 0x702A |
| QuestionId UMA | 0xE3 | 0xB9 |
| Offset UMA (32 bits) | 0x133 | 0xC4 |
| Offset modo | 0x132 | 0xC1 |
| Default UMA | 2048 MiB | 2048 MiB |
| 8G / 16G | Ausentes de la lista | Presentes originalmente |

En AMD CBS, la condición `SuppressIf EqIdVal QuestionId 0x13C Value 0` oculta submenús, incluyendo NBIO. La pregunta 0x13C se almacena en AmdSetup offset 0x1DA. Cambiar ese indicador mostró menús, pero no solucionó el guardado. El análisis previo encontró referencias a sincronización desde AMI (incluido Setup:0x127 para el indicador); se debe considerar una reconstrucción del comportamiento, no una especificación oficial de AMD.

| Tamaño | Valor MiB hexadecimal |
|---|---|
| 2 GiB | 0x800 |
| 4 GiB | 0x1000 |
| 8 GiB | 0x2000 |
| 16 GiB | 0x4000 |

## 3. Evidencia diferencial

La comparación rehecha de NVRAM 2 GiB vs. 4 GiB identifica 133 variables por volcado, 127 iguales y seis distintas: Setup, AmdSetup, AmiMemInfo, NBMemoryLength, AmiHardwareSignatureSetupUpdateCountVar y MonotonicCounter. AmiMemInfo y NBMemoryLength reflejan distribución de memoria; no se demostró que escribirlas configure UMA. El contador tampoco se modificó manualmente.

La comparación rehecha de las dos ROM de 16 MiB detecta 16 450 bytes distintos. En el bloque APCB de offset 0x5F9000 aparece el registro de 8 bytes a partir de 0x5F9CB4: token 0x37B1F8CF (little endian CF F8 B1 37) y valor de 32 bits, 0x800 en el dump 2G y 0x1000 en el dump 4G. El valor empieza en 0x5F9CB8. No se recomienda parchear ese offset directamente. Es evidencia de relación con UMA en esta revisión.

ApcbProbe localiza el protocolo privado APCB, revisión 3, GUID 7189E04E-6284-4953-A543-A31F89A1A7BF, y valida el layout/prologue de la función de lectura. La versión histórica consultó el token UMA en grupo 3 y un segundo token auxiliar, cuyo valor coincidía con un campo de AmdSetup. Su semántica completa no se estableció; la revisión pública omite esa consulta y el valor observado por no ser necesarios. La etapa de diagnóstico ApcbStage2 mostró que era posible modificar temporalmente el token y restaurar el búfer completo, pero no pidió escritura persistente. ApcbCommit no se autorizó; no forma parte de este repositorio.

## 4. Cronología y errores

1. Ediciones aisladas de Setup/AmdSetup: valores de configuración cambiaban sin cambiar VRAM efectiva. No bastaba con escribir offsets.
2. Desbloqueo del menú AMD CBS: permitía seleccionar tamaños, pero el guardado global podía fallar en SoC Miscellaneous Control. GfxOnlyV3 acotó el guardado al formulario, pero AMI seguía en el tamaño antiguo. No se demostró la causa exacta de todos los fallos.
3. Comparación de ROM/NVRAM y diagnóstico APCB: permitió distinguir variables de interfaz y configuración de inicialización. La lectura y prueba temporal verificaron acceso real al parámetro.
4. NativeOpen con AMITSE: guardar 4G dejó inicialmente AMI=4, CBS/APCB=2; tras pasar por la BIOS original se observó 4/4/4 y Windows 4G. NativeUMA amplió temporalmente la HII nativa, mostró 8G/16G y restauró formularios; el primer ensayo de guardado terminó en 2/2/2. La causa exacta de la restauración no quedó demostrada.
5. ExternalUMA y ExternalOpen: se utilizó EDK II de ZEDK y se añadió a la lista AMI de nueve opciones dos OneOfOption con valores 8192 y 16384, reutilizando cadenas verificadas. La modificación HII se conserva solo durante la sesión. Se abre directamente el formulario 0x2787 porque UiApp solo ofrecía Main/Save & Exit en esa ruta.
6. ExternalOpen consiguió 8/2/2 y el valor AMI 8G sobrevivió al reinicio. Windows seguía 2G. Smokeless original se probó y mostró AMD CBS básico, sin NBIO; no se ensayó su guardado de UMA porque el menú no estaba accesible. No es una prueba de incompatibilidad general de Smokeless.
7. CbsSync8 cambió el enfoque: exige AMI=8192, AMD=2048, modo especificado y flag CBS=0; abre el formulario AMD original directamente (0x702A), limita el scope de guardado al formulario y registra F10 para submit. El resultado fue 8/8/8, seguido de Windows con 8G. Esta fue la solución decisiva. No se escriben directamente las tres variables; se aprovecha el guardado del navegador y las rutinas del firmware.
8. CbsSync16 repitió el patrón con AMI=16384 y AMD=8192. Windows mostró 16G. La BIOS original mostró 2G al entrar, pero salir con Discard preservó los 16G. Se guardó 2G desde la BIOS original y se repitió el procedimiento 2→8; el usuario confirmó Windows 8G nuevamente.

## 5. Procedimiento observado (no receta universal)

Este procedimiento describe los binarios históricos probados. Las nuevas compilaciones ApcbProbe y ExternalUMA incorporan huellas SHA-256 y requieren validación física. Véase [reproducción de huellas](REPRODUCCION.md).

Dependencia: ZEDK 20260224 en USB FAT32, con `prepare-setup.nsh` y sus archivos originales. Conservar respaldos fuera del equipo. Verificar identidad y recuperación antes de cualquier prueba. El estado inicial de esta secuencia debe ser AMI/CBS/APCB=2G para CbsSync8. No forzar un preflight que falle. No cambiar otros parámetros.

```text
ApcbProbe.efi
prepare-setup.nsh
ExternalUMA.efi
ExternalOpen.efi
```

El script de preparación intentaba activar AmiSetupFormSetVar; la variable no existía en este equipo, pero el navegador externo se cargaba. ExternalUMA verificó 9 opciones originales más las dos nuevas. ExternalOpen abre el formulario AMI; elegir 8G, Enter, Esc y confirmar Y al solicitar guardar. **La versión histórica de ExternalOpen muestra una advertencia de vista previa; no impide guardar.** Se conserva tal cual, porque es el binario utilizado; aclarar esta inconsistencia antes de una distribución pública.

```text
ApcbProbe.efi
CbsSync8.efi
```

La lectura intermedia esperada es AMI=0x2000 y CBS/APCB=0x800. En el formulario AMD original seleccionar 8G, Enter, F10 para guardar y Esc. No usar UiApp ni cambiar el indicador de menús. Verificar:

```text
ApcbProbe.efi
```

Solo se observó éxito cuando AMI, CBS y APCB mostraron 0x2000. Luego se ejecutó `reset`, se inició Windows directamente y se verificó la memoria de GPU dedicada en el Administrador de tareas. El resultado de ApcbProbe antes de reiniciar no garantiza por sí solo el arranque o la persistencia.

Para el ensayo 8→16, se utilizó la misma preparación, seleccionando 16G en AMI y utilizando CbsSync16 (espera AMD=8G, AMI=16G). Se seleccionó 16G en AMD CBS, F10 y Esc, se comprobó 0x4000 en los tres y se reinició. No se afirma que 16G sea mejor para uso diario. Para volver a 8G se usó la BIOS original para volver primero a 2G y luego se repitió el flujo comprobado. La variante CbsBack8 no fue probada y no se incluye.

## 6. Qué debió hacerse primero

Establecer un estado de referencia y comparar 2G con 4G; identificar las dos preguntas IFR, verificar el token APCB, usar el navegador externo para establecer AMI y luego abrir directamente el formulario CBS con guardado acotado. Separar verificación de menú, lectura de variables, confirmación de persistencia y resultado en Windows. La secuencia abreviada es una conclusión retrospectiva, no algo que pudiera saberse con certeza antes de analizar esta placa.

## 7. Smokeless y ZEDK

Smokeless documenta la sustitución del navegador de formularios por EDK II y advierte que algunas opciones no funcionan o pueden no guardarse, particularmente Setup de AMI. ZEDK reconoce esa inspiración y facilita la compilación desde fuentes. Nuestra investigación reutilizó el navegador de ZEDK y desarrolló cinco aplicaciones específicas; no requiere ejecutar ni redistribuir los binarios de Smokeless. Los archivos de Smokeless fueron útiles para contrastar su mecanismo y entender la diferencia entre ocultamiento y guardado, pero no son los que ejecutaron el cambio final.

Referencias: https://github.com/DavidS95/Smokeless_UMAF ; https://github.com/kohlschutter/zedk ; https://github.com/tianocore/edk2 ; https://uefi.org/specs/UEFI/2.10/35_HII_Configuration_Processing_and_Browser_Protocol.html ; https://uefi.org/specs/UEFI/2.11/34_HII_Protocols.html .

## 8. Limitaciones y publicación

Prueba de una sola máquina, sin recuperación independiente verificada. No se ha identificado exhaustivamente la lógica privada de AMD ni se ha demostrado que la sincronización sea necesaria en toda plataforma. No se probaron versiones de BIOS diferentes ni se documentó un ensayo controlado de rendimiento, estabilidad prolongada o arranque tras desconexión eléctrica. No divulgar ROM, NVRAM, números de serie, claves, direcciones MAC, documentos bajo NDA ni material de terceros sin licencia. Revisar el código, las advertencias de interfaz, la licencia y la privacidad de las fotos antes de publicar. Documentar asistencia de IA y ejecución física del propietario.
