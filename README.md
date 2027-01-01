# Beryl Player Skin Creator

![ico](/icon/beryl_icon.png)

Editor de skins `.sck` para Beryl Player, escrito en C con GTK3.

**Versión:** 1.0.0

## Características

- Crear, abrir y guardar skins `.sck`.
- Edición de 38 colores con selector.
- Vista previa en vivo (es una aproximación al aspecto del reproductor).
- Aviso antes de descartar cambios sin guardar.
- Conserva las claves que no reconoce al volver a guardar.

## Imágenes del Programa

![img](Img/img1.png)
![img](Img/img2.png)

## Requisitos

GCC, Make, pkg-config y los archivos de desarrollo de GTK3.

| Distribución | Comando |
|---|---|
| Debian, Ubuntu, Mint | `sudo apt install build-essential pkg-config libgtk-3-dev` |
| Fedora | `sudo dnf install gcc make pkgconf-pkg-config gtk3-devel` |
| Arch | `sudo pacman -S base-devel gtk3` |

## Compilación y ejecución

```bash
make
./beryl-skin-creator              # skin nuevo
./beryl-skin-creator Adwaita.sck  # abrir un skin
```

## Instalación

```bash
make install    # instala en ~/.local
make uninstall  # desinstala
```

La instalación agrega el programa al menú de aplicaciones con su icono. En Wayland, ábralo desde el menú para que el icono aparezca en la barra de tareas.

## Uso

1. Pulse **Nuevo** o **Abrir**.
2. Escriba el nombre del skin.
3. Cambie los colores y revise la vista previa. Al pasar el cursor sobre una etiqueta se muestra su clave.
4. Pulse **Guardar** o **Guardar como**.

| Atajo | Acción |
|---|---|
| Ctrl+N | Nuevo |
| Ctrl+O | Abrir |
| Ctrl+S | Guardar |
| Ctrl+Shift+S | Guardar como |

## Formato `.sck`

Archivo de texto con una entrada `clave=valor` por línea. Los colores se guardan como `#RRGGBB`.

```
# Beryl Player Skin - Adwaita
name=Adwaita
window_bg=#F6F5F4
lcd_fg=#3584E4
```

Si faltan colores al abrir un skin, se completan con los valores de Adwaita.

## Archivos

| Archivo | Descripción |
|---|---|
| `main.c` | Código fuente |
| `Makefile` | Compilación e instalación |
| `beryl-skin-creator.desktop` | Lanzador del menú |
| `beryl_icon.png` | Icono |
| `Adwaita.sck` | Skin de ejemplo |
| `LICENSE` | Texto de la licencia GPL v3 |

## Créditos

Creado por Alan Rodriguez <taketoalan@gmail.com>  
Asistido por @Gemini AI @ Open Code Big Pickle @ Claude Sonnet 5.6

## Licencia

Copyright (C) 2027 Alan Rodriguez

Software libre bajo la Licencia Pública General GNU, versión 3 o posterior (GPL-3.0-or-later). Se distribuye sin ninguna garantía. Vea [LICENSE](LICENSE).

