# Copyright (C) 2019-2021 Nikita Tseykovets
# Licensed under GPL-2.0-or-later, as the original add-on.
"""Keep Captain configuration inside the driver package across upgrades."""
from pathlib import Path
import shutil

import addonHandler
import globalVars


def onInstall():
    addonPath = Path(__file__).resolve().parent
    destination = addonPath / "synthDrivers" / "captain" / "captaintts_data"
    candidates = [
        Path(addon.path) / "synthDrivers" / "captain" / "captaintts_data"
        for addon in addonHandler.getAvailableAddons()
        if addon.manifest["name"].lower() == "captain"
        and Path(addon.path).resolve() != addonPath
        and not addon.isPendingInstall
        and (Path(addon.path) / "synthDrivers" / "captain" / "lib").is_dir()
    ]
    candidates.append(Path(globalVars.appArgs.configPath) / "captaintts_data")
    for source in candidates:
        if not source.is_dir():
            continue
        destination.mkdir(parents=True, exist_ok=True)
        for original in source.glob("*.txt"):
            shutil.copy2(original, destination / original.name)
        break
