# PlatformIO kennt src_dir nur global. Dieses Skript setzt es pro Umgebung
# aus der Option "custom_src_dir" (hier: Display-Sketch).
Import("env")  # noqa: F821
import os
d = env.GetProjectOption("custom_src_dir", "")  # noqa: F821
if d:
    env.Replace(PROJECT_SRC_DIR=os.path.join(env.subst("$PROJECT_DIR"), d))  # noqa: F821
