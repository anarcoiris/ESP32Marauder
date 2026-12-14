# Manual Divulgativo y Guía de Laboratorio: `Flipper Killer MK II (V8.2 Edge)` + `ESP32Marauder`

> [!IMPORTANT]
> **Compromiso Ético, Educativo y Legal (DevSecOps & Laboratorio)**
>
> Esta guía ha sido escrita con un propósito **100% divulgativo, académico y de formación en DevSecOps y seguridad defensiva**.
> Todas las prácticas descritas deben ejecutarse **exclusivamente en redes, equipos y entornos de laboratorio propios**, o sobre infraestructuras donde exista **autorización expresa y por escrito del propietario**.
> Nunca utilices herramientas de análisis de radiofrecuencia contra redes o dispositivos ajenos: además de ser ilegal, el aprendizaje real en ciberseguridad nace de entender cómo funcionan los protocolos por dentro para poder defenderlos mejor.

---

## 1. ¿Qué es la `Flipper Killer MK II` y qué problema resuelve?

En el mundo del hardware para auditoría y aprendizaje inalámbrico, es habitual encontrarse con un dilema: o bien usas una placa **dependiente** (que solo funciona pinchada en el Flipper Zero), o bien usas una placa **genérica** sin conectividad ni protecciones eléctricas pensadas para coexistir con otros módulos.

La **Flipper Killer MK II (`V8.2 Edge Standalone`)** nace para unir ambos mundos en una sola PCB compacta de `67.00 × 47.00 mm`:

1. **Funciona acoplada al Flipper Zero (`J2`):** encaja de forma nativa en el header GPIO superior (con el hueco central reglamentario de `17.78 mm` entre `Pin 8` y `Pin 9` y a `2.30 mm` del borde inferior para quedar enrasada).
2. **Funciona de manera autónoma (*Standalone*):** basta con conectarla a un cargador USB-C o *powerbank* (`J1`) y mantener pulsado el botón **`SW2` (`BOOT`)** para levantar su propia red Wi-Fi (`FlipperKiller-AP`) y controlarla desde el navegador del móvil (`http://192.168.4.1`).
3. **Funciona como laboratorio USB desde el PC:** gracias a **`DualSerial`**, puedes enviar comandos desde tu ordenador por USB-C mientras observas la misma salida en el Flipper Zero o en la consola web.
4. **Arquitectura eléctrica segura (OR-ing con diodos Schottky):** puedes tener el Flipper Zero conectado **y** el cable USB-C enchufado al PC al mismo tiempo sin riesgo de cortocircuitos ni corrientes de retorno.

---

## 2. Arquitectura Hardware (Explicada de forma sencilla)

### 2.1 El Cerebro: `ESP32-S3-WROOM-1U-N8R8`
La placa monta un módulo `ESP32-S3` con **8 MB de Flash** y **8 MB de PSRAM Octal (`N8R8`)** más conector de antena externa `U.FL`.

> [!NOTE]
> **¿Por qué hay pines que no se tocan?**
> En los módulos `N8R8`, la memoria PSRAM Octal se comunica internamente usando **`GPIO35`, `GPIO36` y `GPIO37`**. En el diseño de la `V8.2`, esos tres pines se dejan estrictamente libres (`NC`) para garantizar estabilidad absoluta al compilar con `OPI PSRAM` sin conflictos de memoria.

### 2.2 Sistema de Alimentación Dual OR-ing (`BAT54C`)
Uno de los puntos más elegantes de la `V8.2` es cómo gestiona la energía sin interruptores manuales. Utiliza **dos diodos Schottky dobles de cátodo común (`BAT54C`)**:

```mermaid
flowchart LR
    USB["J1: USB-C (5.0V)\nPWR_5V_USB"] -->|"D1 Pin 1 (BAT54C)"| VSYS["Nodo VSYS (~4.75V)\n+ C1 10uF"]
    FLIP5["J2 Pin 1: Flipper / Sandwich 5V\nPWR_5V_FLIPPER_IN"] -->|"D1 Pin 2 (BAT54C)"| VSYS
    VSYS --> LDO["U1: AMS1117-3.3\n(Regulador 800 mA)"]
    LDO --> ESP3["PWR_3V3_ESP (3.3V)\n+ C2 10uF + C3 100nF"]
    ESP3 --> U2["U2: ESP32-S3-WROOM-1U-N8R8\n+ J_SD1 MicroSD"]
    ESP3 -->|"D2 Pin 1 (BAT54C)"| RF3["PWR_3V3_RF (~3.05-3.3V)\n+ C_RF1 10uF + C_RF2 100nF"]
    FLIP3["J2 Pin 9: Flipper / Sandwich 3V3\nPWR_3V3_FLIPPER"] -->|"D2 Pin 2 (BAT54C)"| RF3
    RF3 --> MODS["CC1101 (Sub-GHz)\n+ nRF24L01+ (2.4 GHz)"]
```

**¿Qué significa esto en la práctica?**
- **Si solo conectas el USB-C (`J1`):** `D1` alimenta el regulador `AMS1117-3.3` y genera `3.3 V` para el `ESP32-S3`, la microSD y los módulos RF (`~3.05 V` vía `D2`), bloqueando cualquier retorno hacia los pines expuestos de `J2`. No hay tensión peligrosa en el conector del Flipper.
- **Si la pinchas en el Flipper Zero (`J2`) y además conectas el USB-C:** `D1` y `D2` actúan como válvulas antirretorno. Ninguna fuente empuja corriente hacia la otra, protegiendo tanto el puerto USB de tu portátil como la placa base del Flipper Zero.

### 2.3 Ecosistema de Radios y Bus SPI Compartido
La PCB `V8.2 Edge` integra el bus necesario para **tres mundos inalámbricos**:
1. **Wi-Fi 2.4 GHz y Bluetooth Low Energy (BLE 5.0):** integrados directamente en el `ESP32-S3` y gestionados por este firmware `ESP32Marauder`.
2. **Sub-GHz (`CC1101`) y 2.4 GHz propietario (`nRF24L01+`):** la PCB ya incluye zócalos dedicados con resistencias serie de aislamiento (`330 Ω`) y pull-ups/pull-downs para evitar conflictos en el bus SPI compartido (`MOSI=11`, `SCK=12`, `MISO=13`) cuando el Flipper Zero o un firmware futuro tomen el control de esas radios.
3. **Ranura microSD (`J_SD1`):** conectada al mismo bus SPI con su propia línea `CS = GPIO 10` (`pull-up 10 kΩ`) para guardar capturas `.pcap` sin depender del almacenamiento del Flipper.

### 2.4 Mapa Completo de Pines (`ESP32-S3`)

| Subsistema | GPIO | Función / Red en PCB | Detalle para el usuario |
| :--- | :---: | :--- | :--- |
| **USB-C Nativo (`J1`)** | `19` / `20` | `USB_ESP_DN` / `USB_ESP_DP` | Consola serie PC y flasheo directo sin chip puente UART |
| **UART Flipper (`J2`)** | `43` (`TX0`) / `44` (`RX0`) | `UART_ESP_TX` / `UART_ESP_RX` | Comunicación con la app Marauder del Flipper (`115200` baudios) |
| **Bus SPI Compartido** | `11` / `12` / `13` | `MOSI` / `SCK` / `MISO` | Compartido entre microSD y zócalos RF (aislamiento `330 Ω`) |
| **MicroSD (`J_SD1`)** | `10` | `SD_SPI_CS` | Chip Select de la tarjeta microSD (`HAS_SEPARATE_SD`) |
| **Botón `SW2` (`BOOT`)** | `0` | `BOOT_ESP_IO0` | Pulsación larga (> 1.2 s) activa/desactiva `MobileAP`; + `RESET` entra en bootloader |
| **Botón `SW1` (`RESET`)** | `EN` | `EN_ESP_RESET` | Reinicio hardware de la placa |
| **LED de Estado (`LED1`)** | `4` | `LED_STATUS_IO4` | LED verde (`ACT_LED_PIN`): parpadea 3 veces al arrancar |
| **Sub-GHz `CC1101`** *(hardware V8.2)* | `1`, `2`, `38` | `CSN`, `GDO0`, `GDO2` | Rutados en la PCB para uso desde Flipper o firmwares futuros |
| **Radio `nRF24L01+`** *(hardware V8.2)* | `48`, `47`, `21` | `CSN`, `CE`, `IRQ` | Rutados en la PCB para uso desde Flipper o firmwares futuros |

> [!TIP]
> **Nota sobre esta compilación (`Release_Flipper_Killer`):**
> El firmware incluido en `Release_Flipper_Killer/` activa **Wi-Fi, BLE, MicroSD (`GPIO 10–13`), DualSerial (`GPIO 43/44` + USB-C), LED de estado (`GPIO 4`) y MobileAP (`GPIO 0`)**. Los zócalos `CC1101` y `nRF24L01+` permanecen físicamente listos en la PCB `V8.2` para cuando los uses desde el Flipper Zero o con firmwares dedicados.

---

## 3. Arquitectura Software: Cómo funciona `DualSerial` + `MobileAP`

En un firmware clásico de `ESP32`, `Serial` apunta solo a un puerto (o el USB o el UART). En esta modificación de `ESP32Marauder` hemos creado **`DualSerial`** ([DualSerial.h](file:///c:/Users/soyko/Documents/esp32_marauder/ESP32Marauder/esp32_marauder/DualSerial.h)), una clase puente que hace tres cosas a la vez:

1. **Escucha comandos** tanto desde el puerto **USB-C (`HWCDCSerial`)** como desde el **Flipper Zero (`Serial0`, GPIO 43/44)** a `115200` baudios.
2. **Replica cada byte de salida** simultáneamente hacia el PC, hacia el Flipper Zero y hacia un **buffer circular en RAM de 4096 bytes** (`mobileLogWrite`).
3. **Alimenta la WebUI de `MobileAP`** ([MobileAP.cpp](file:///c:/Users/soyko/Documents/esp32_marauder/ESP32Marauder/esp32_marauder/MobileAP.cpp)): cuando activas el modo autónomo, el servidor web embebido lee ese buffer cada segundo (`/api/log`) y envía comandos directamente al intérprete CLI (`/api/cmd?c=...`).

---

## 4. Puesta en Marcha y Flasheo del Firmware

En la carpeta `Release_Flipper_Killer/` tienes los binarios listos para grabar en la flash de 4 MB (`esp32:esp32:esp32s3:CDCOnBoot=cdc,PartitionScheme=min_spiffs`).

### Paso 1: Entrar en modo Bootloader (si es la primera vez o no responde el puerto)
1. Conecta un cable **USB-C de datos** al puerto `J1`.
2. Mantén pulsado **`SW2` (`BOOT`)**.
3. Pulsa y suelta **`SW1` (`RESET`)**.
4. Suelta **`SW2` (`BOOT`)**. El PC detectará el puerto serie nativo del ESP32-S3 (`COMx` en Windows o `/dev/ttyACMx` en Linux).

### Paso 2: Grabar la imagen con `esptool`
Asegúrate de tener `esptool` instalado (`pip install esptool`) y ejecuta desde la raíz del repositorio:

**Opción recomendada (imagen completa unificada en `0x0`):**
```powershell
esptool --chip esp32s3 --port COMx --baud 921600 --before default_reset --after hard_reset write_flash -z --flash-mode dio --flash-freq 80m --flash-size 4MB 0x0 Release_Flipper_Killer/esp32_marauder.ino.merged.bin
```

**Opción por particiones (`flash_args`):**
```powershell
esptool --chip esp32s3 --port COMx --baud 921600 --before default_reset --after hard_reset write_flash -z --flash-mode dio --flash-freq 80m --flash-size 4MB `
  0x0    Release_Flipper_Killer/esp32_marauder.ino.bootloader.bin `
  0x8000 Release_Flipper_Killer/esp32_marauder.ino.partitions.bin `
  0xe000 Release_Flipper_Killer/boot_app0.bin `
  0x10000 Release_Flipper_Killer/esp32_marauder.ino.bin
```

### Paso 3: Verificar el arranque
Tras el reinicio automático, observa el **LED verde (`LED1`, GPIO 4)**: debe realizar **3 parpadeos rápidos** (80 ms encendido / 80 ms apagado). Eso confirma que el firmware ha iniciado correctamente.

---

## 5. Los Tres Modos de Uso en tu Laboratorio

### Modo A: Standalone con el Móvil (`MobileAP`)
El modo más cómodo cuando no quieres llevar portátil ni depender del Flipper Zero:
1. Alimenta la placa por USB-C (cargador, batería externa o PC).
2. Mantén pulsado **`SW2` (`BOOT`) durante más de 1.2 segundos** (también puedes activarlo por consola con `mobileap on`).
3. En tu teléfono o tablet, conéctate a la red Wi-Fi:
   - **SSID:** `FlipperKiller-AP`
   - **Contraseña:** `flipperkiller`
4. Si no salta automáticamente el portal cautivo, abre el navegador y entra en **`http://192.168.4.1`**.
5. Verás un panel dividido en pestañas (**WiFi**, **BLE**, **Captura**, **Sistema**) con botones rápidos y una terminal en vivo.
6. Para apagar el punto de acceso, vuelve a mantener pulsado **`SW2`** > 1.2 s o ejecuta `mobileap off`.

### Modo B: Conectada al Flipper Zero (`UART`)
1. Apaga o desacopla con cuidado y alinea los 18 pines de `J2` en el header superior del Flipper Zero.
2. Abre en el Flipper la aplicación **ESP32 WiFi Marauder** (*Apps → GPIO*).
3. La placa responderá por `Serial0` (`115200` baudios) sin necesidad de configurar nada extra.

### Modo C: Consola Interactiva por PC (`USB-C`)
1. Conecta el USB-C al ordenador.
2. Abre tu terminal serie favorito (PuTTY, Tera Term, `screen`, Arduino Serial Monitor o Web Serial) a **`115200` baudios**.
3. Pulsa `Enter` para ver el prompt `> ` y escribe `help`.

---

## 6. Talleres Divulgativos de Aprendizaje (DevSecOps en Laboratorio Propio)

> [!NOTE]
> **¿Cómo sacar el máximo partido educativo a estos talleres?**
> Monta un pequeño laboratorio en casa con **tu propio router de pruebas** (o el hotspot de un segundo móvil tuyo) y una tarjeta **microSD formateada en FAT32** insertada antes de encender la placa. Así podrás ver la teoría de redes en acción y verificar tus propias defensas.

### Taller 1: ¿Cómo "anuncian" su presencia las redes Wi-Fi? (Beacons y Espectro)
**Concepto teórico:** Un punto de acceso Wi-Fi no espera en silencio a que te conectes; varias veces por segundo emite tramas de gestión llamadas **Beacons** anunciando su nombre (SSID), su dirección física (BSSID/MAC), el canal en el que trabaja y qué seguridad exige (WPA2, WPA3 o abierta).

1. Lanza un escaneo pasivo de puntos de acceso:
   ```text
   scanap
   ```
2. Tras unos 10–15 segundos, detén el escaneo y muestra la tabla recopilada:
   ```text
   stopscan
   list -a
   ```
3. **Qué aprenderás observando tu red de laboratorio:**
   - **Canales y solapamiento:** En 2.4 GHz solo los canales **1, 6 y 11** no se solapan entre sí. Si tu router está en un canal intermedio (p. ej. el 3 o el 8), sufre interferencias de ambos lados.
   - **RSSI (Intensidad de señal):** Valores cercanos a `-40 dBm` indican mucha cercanía; por debajo de `-80 dBm` la conexión suele ser inestable.
   - **Higiene criptográfica:** Comprueba que tu red aparece con cifrado moderno (WPA2-AES o WPA3) y no con protocolos obsoletos o sin cifrar.

---

### Taller 2: ¿Cómo buscan redes tus dispositivos? (Estaciones y Probe Requests)
**Concepto teórico:** Cuando tu móvil o portátil tiene el Wi-Fi encendido, emite tramas *Probe Request* preguntando qué redes conocidas hay alrededor, y mantiene intercambio constante de tramas con el router al que está asociado.

1. Fija la escucha en el canal exacto de tu router de laboratorio (por ejemplo, el canal 6):
   ```text
   channel -s 6
   ```
2. Observa las tramas Beacon o descubre qué dispositivos cliente (estaciones) están activos en ese canal:
   ```text
   sniffbeacon
   ```
   *(O bien usa `scansta` para listar estaciones asociadas).*
3. Detén la escucha al terminar:
   ```text
   stopscan
   ```
4. **Lección DevSecOps:** Comprenderás por qué los sistemas operativos modernos utilizan **aleatorización de direcciones MAC** (*MAC Randomization*) al escanear redes: si un dispositivo emitiera siempre su MAC real de fábrica en los *Probe Requests*, podría ser rastreado físicamente en cualquier lugar.

---

### Taller 3: Fundamentos de WIDS — Detección de Tramas de Desautenticación
**Concepto teórico:** En el estándar clásico 802.11, las tramas de gestión (como una orden de desconexión o *Deauth*) viajaban originalmente sin cifrar ni firmar. Los sistemas corporativos de detección de intrusiones inalámbricas (**WIDS/WIPS**) monitorizan el espectro precisamente para alertar cuando aparecen picos anómalos de estas tramas.

1. Fija el canal de tu red de pruebas (`channel -s <canal>`).
2. Activa el monitor pasivo de desautenticación:
   ```text
   sniffdeauth
   ```
3. Observa la consola mientras desconectas y reconectas de forma normal un dispositivo tuyo en tu router de pruebas.
4. Detén el monitor con `stopscan`.
5. **Aplicación práctica en DevSecOps:** Este taller ilustra la importancia crítica de activar **802.11w / PMF (*Protected Management Frames*)** en routers y puntos de acceso empresariales o domésticos. Con PMF obligatorio (estándar en WPA3 y opcional en WPA2), las tramas de gestión se autentican criptográficamente y no pueden falsificarse.

---

### Taller 4: Captura en microSD y Análisis Forense con Wireshark
**Concepto teórico:** La mejor forma de entender un protocolo de red es abrir una captura real (`.pcap`) en **Wireshark** y ver capa por capa cómo viajan los bits por el aire.

1. Verifica que la microSD (FAT32) se montó al arrancar (si no apareció error `Failed to mount SD Card`).
2. Fija el canal de tu red de pruebas y captura tramas en crudo:
   ```text
   channel -s 6
   sniffraw
   ```
   *(Si quieres estudiar en tu propio laboratorio cómo se negocia la clave de sesión WPA2 al conectar tu teléfono a tu router, puedes usar `sniffpmkid` de forma pasiva mientras reconectas tu dispositivo).*
3. **Importante:** detén la captura con `stopscan` para que el firmware cierre y guarde correctamente el archivo `.pcap` en la microSD.
4. Extrae la tarjeta, ábrela en tu ordenador y carga el `.pcap` en **Wireshark**.
5. **Filtros recomendados para explorar el archivo:**
   - `wlan.fc.type_subtype == 0x08` → Muestra solo los **Beacons** (abre el apartado *IEEE 802.11 Wireless Management* para ver las capacidades anunciadas por tu router, como RSN/WPA2 o PMF).
   - `wlan.fc.type_subtype == 0x04` → Muestra **Probe Requests**.
   - `eapol` → Muestra los 4 mensajes del **4-Way Handshake** que ocurren cuando tu dispositivo demuestra conocer la contraseña sin enviarla nunca en texto claro.

---

### Taller 5: Inventario de Dispositivos BLE (IoT y Wearables Propios)
**Concepto teórico:** Bluetooth Low Energy (BLE) funciona mediante pequeños paquetes de anuncio (*Advertising*) que emiten relojes, pulseras, sensores domóticos o balizas para indicar su presencia y servicios.

1. Inicia el escaneo pasivo BLE:
   ```text
   sniffbt
   ```
2. Tras unos segundos, detén el escaneo y revisa los resultados:
   ```text
   stopscan
   list -b
   ```
3. **Reflexión de privacidad IoT:** Comprueba qué dispositivos de tu entorno propio emiten su nombre comercial en claro por BLE y cuáles rotan su dirección aleatoria para proteger la privacidad del usuario.

---

## 7. Buenas Prácticas de Operación y Solución de Problemas

### Reglas básicas para cuidar tu hardware y tus sesiones
- **Siempre `stopscan` antes de cambiar de tarea:** detén cualquier escaneo o captura antes de lanzar otro comando, cambiar de canal o apagar `MobileAP`.
- **Convivencia entre `MobileAP` y escaneo Wi-Fi:** la radio Wi-Fi del `ESP32-S3` es única. Si estás conectado a `FlipperKiller-AP` (`192.168.4.1`) y lanzas un escaneo que salta de canal, la interfaz web puede pausarse unos segundos mientras la radio cambia de canal; al ejecutar `stopscan`, se estabiliza de nuevo.
- **No extraigas la microSD en caliente durante una captura:** ejecuta `stopscan` primero para evitar corrupción del sistema de archivos FAT32.

### Diagnóstico rápido de incidencias

| Síntoma | Causa más probable | Cómo solucionarlo |
| :--- | :--- | :--- |
| **El PC no detecta puerto serie** | Cable USB-C solo de carga o falta entrar en bootloader | Usa un cable USB-C de datos. Para flashear: mantén `SW2` (`BOOT`) + pulsa `SW1` (`RESET`). |
| **`SW2` no activa `MobileAP`** | Pulsación inferior a 1.2 segundos | Mantén `SW2` pulsado > 1.2 s hasta ver en consola `[MobileAP] Red Wi-Fi lista...` o que aparezca `FlipperKiller-AP`. |
| **`Failed to mount SD Card`** | Formato distinto a FAT32 o inserción tras el arranque | Formatea la microSD en **FAT32** e insértala **antes** de dar corriente a la placa. |
| **La WebUI `192.168.4.1` no abre** | El móvil prioriza datos móviles al no haber Internet en el AP | Desactiva temporalmente los datos móviles o confirma mantener la conexión Wi-Fi con `FlipperKiller-AP`. |
| **Sin respuesta en Flipper Zero** | Mala alineación en `J2` o velocidad UART distinta | Comprueba que `J2` encaja completo en el Flipper y que la app Marauder usa `115200` baudios. |

---

## 8. Chuleta de Comandos CLI

| Comando | Qué hace |
| :--- | :--- |
| `help` | Lista todos los comandos soportados por esta versión |
| `mobileap on` / `off` / `status` | Gestiona el punto de acceso web (`FlipperKiller-AP` en `192.168.4.1`) |
| `scanap` | Escanea puntos de acceso Wi-Fi cercanos |
| `scansta` | Escanea dispositivos cliente (estaciones) |
| `list -a` | Imprime la tabla de APs detectados |
| `list -b` | Imprime la tabla de dispositivos BLE detectados |
| `channel -s <1-14>` | Fija el canal Wi-Fi de escucha |
| `sniffbeacon` | Muestra tramas Beacon 802.11 |
| `sniffdeauth` | Monitoriza tramas de desautenticación (WIDS educativo) |
| `sniffraw` | Captura paquetes 802.11 en crudo hacia la microSD (`.pcap`) |
| `sniffpmkid` | Captura pasiva de intercambios EAPOL/PMKID en laboratorio propio |
| `sniffbt` | Escanea anuncios Bluetooth Low Energy (BLE) |
| `remoteid scan` | Escucha tramas estándar RemoteID (ASTM F3411) en espacios autorizados |
| `stopscan` | Detiene cualquier operación activa y cierra archivos en la SD |
