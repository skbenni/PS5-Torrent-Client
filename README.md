# PS5 Torrent Optimized

> **Cliente BitTorrent optimizado para velocidad en PS5** - Payload ELF para firmware 13.60

[![Build](https://github.com/skbenni/PS5-Torrent-Client/actions/workflows/build.yml/badge.svg)](https://github.com/skbenni/PS5-Torrent-Client/actions/workflows/build.yml)
[![Version](https://img.shields.io/badge/version-0.1.0-7c5cff?style=for-the-badge)](https://github.com/skbenni/PS5-Torrent-Client/releases)
[![Platform](https://img.shields.io/badge/platform-PS5-006FCD?style=for-the-badge&logo=playstation)](https://github.com/skbenni/PS5-Torrent-Client)
[![Language](https://img.shields.io/badge/language-C-14b8a6?style=for-the-badge&logo=c)](https://github.com/skbenni/PS5-Torrent-Client)

## Características

- ⚡ **Optimizado para velocidad** - Mínima overhead, I/O directo, protocol buffer parsing
- 📁 **Selección de .txt con magnet link** - UI web permite elegir archivo `.txt` en el almacenamiento PS5 que contiene el magnet
- 📂 **Ruta de descarga configurable** - Elige USB, M.2 NVMe o almacenamiento interno
- 🌐 **Panel web en puerto 12389** - Accesible desde navegador PS5 o PC
- 🚀 **Payload ELF en puerto 9021** - Compatible con loaders estándar (GoldHEN, etc.)
- 📦 **fPKG para Mídias** - Instala como aplicación nativa
- 🔧 **Upload por FTP o pldmanager** - Despliegue automático

## Arquitectura

```
src/
├── main.c          # ELF entry point, init SDK, listeners 9021/12389
├── torrent.c       # Magnet + .torrent parsing (bencode, SHA1)
├── bencode.c       # Minimal bencode decoder
├── net_utils.c     # HTTP request/response, sockets
├── http_server.c   # HTTP server async (select loop)
├── http_web.c      # Embedded HTML+JS panel
├── storage.c       # USB/M.2/Internal path resolution
├── ui.c            # klog/printf logging
└── app_log.c       # Timestamped log file
```

## Build (macOS)

Requisitos: macOS + Homebrew + Command Line Tools.

```bash
./setup.sh
# Compila: PS5TorrentOptimized.elf
```

Para solo SDK:

```bash
./setup.sh --sdk-only
```

Build completo + deploy a PS5:

```bash
./setup_pkg.sh --deploy 192.168.1.100
# o
PS5_HOST=192.168.1.100 PS5_PORT=9021 make test
```

## Uso en PS5

1. **Loader**: Envía `PS5TorrentOptimized.elf` al puerto 9021
2. **Panel**: Abre `http://IP_DE_TU_PS5:12389/panel`
3. **Agregar torrent**: Selecciona `.txt` con magnet link → "Cargar"
4. **Ruta descarga**: Escribe ruta (ej. `/user/external/downloads`) → "Establecer ruta"
5. **Monitoreo**: Velocidad, peers, ETA en tiempo real

## Formato .txt para magnet

```text
magnet:?xt=urn:btih:HASH_DE_40_CHARS&dn=Nombre&tr=udp://tracker...
```

## Variables de entorno

| Variable | Default | Descripción |
|----------|---------|-------------|
| `PS5_PAYLOAD_SDK` | `.deps/ps5-payload-sdk` | Ruta SDK |
| `PS5_HOST` | - | IP PS5 para deploy |
| `PS5_PORT` | `9021` | Puerto loader |

## Estructura de almacenamiento PS5

```
/user/home/          # Interno (home)
/user/external/      # USB externo
/user/m2/            # M.2 NVMe
/system_data/        # Sistema
```

## CI/CD

GitHub Actions compila automáticamente en macOS-latest y sube el `.elf` como artifact.

## Licencia

MIT - Código original, sin dependencias del repo Phoenixx1202/PS5Torrent.

---

**⚠️ Advertencia**: Solo para contenido que tengas derecho a descargar. Homebrew puede violar TOS de Sony. Úsalo bajo tu responsabilidad.