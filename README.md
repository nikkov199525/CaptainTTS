# Captain TTS для Android

Captain TTS — синтезатор речи для Android. Это реконструкция проекта [Tiflocomp](http://tiflocomp.ru/), ставшая возможной после того, как нашлись исходники, ранее опубликованные в рассылке Tiflocomp.

## Совместимость

Android 4.4 и новее, ARMv7 и ARM64.

## Сборка

Нужны JDK 17 или новее, Android SDK 37, Build Tools 36.0.0, NDK 23.2.8568313 и CMake 3.22.1. Запустите задачу Gradle `assembleRelease` через Gradle Wrapper или Android Studio. При отсутствии ключа используется отладочная подпись.
