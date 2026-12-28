# Ejemplos del motor

Demostraciones manuales de las funciones implementadas. Cada ejemplo se compila como un ejecutable independiente. Los nombres de algunas carpetas pertenecen al plan inicial y no coinciden con su contenido actual; esta tabla indica qué ejecuta cada una.

| Carpeta | Ejecutable CMake | Contenido actual |
|---|---|---|
| `01-hello-world` | `01-hello-world` | Operaciones matemáticas y transformaciones; imprime resultados |
| `02-collision-test` | `02-window-test` | Ventana GLFW |
| `03-constraints` | `03-vulkan-init` | Inicialización Vulkan |
| `04-character-controller` | `04-vulkan-triangle` | Renderizado de un triángulo; no implementa un personaje |
| `05-cube` | `05-cube` | Cubo 3D |
| `06-debug-renderer` | `06-debug-renderer` | Dibujo de primitivas de depuración |
| `07-stress-test` | `07-stress-test` | Escena de 125 cubos y estadísticas de rendimiento |
| `08-model-loader` | `08-model-loader` | Carga de modelos OBJ mediante Assimp |
| `09-falling-cubes` | `09-falling-cubes` | 20 cubos con gravedad y colisiones mediante Jolt |

## Ejecución

Tras compilar desde la raíz del repositorio:

```bash
cd build/examples
./08-model-loader
```

Los recursos se copian al directorio de los ejecutables durante la compilación. Las rutas usadas por las demos son relativas al directorio de trabajo, por lo que deben ejecutarse desde ese directorio. En generadores con varias configuraciones, la ubicación puede variar.

El ejemplo matemático imprime resultados sin comprobarlos mediante aserciones. Las escenas gráficas requieren inspección visual; estas demos no sustituyen pruebas automáticas. Las cifras de FPS dependen del hardware, modo de compilación y carga de la escena.

## Ejecutar Falling Cubes en CLion

Seleccionar **Falling Cubes (CMake)** en el selector de ejecución y pulsar Run. La configuración compartida está en `.run/Falling_Cubes.run.xml`: compila el target `09-falling-cubes` del perfil Debug y ejecuta desde `cmake-build-debug/examples`, donde se copian los shaders.

Si la configuración no aparece, recargar el proyecto CMake. Evitar las configuraciones de tipo **C/C++ File** para estas demos: compilan un archivo aislado y no incorporan las rutas de encabezados ni las bibliotecas del motor definidas en CMake. Si se cambia el directorio de compilación del perfil Debug, actualizar también el directorio de trabajo de la configuración.
