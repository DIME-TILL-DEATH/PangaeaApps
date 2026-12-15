# Ручная нотариализация Pangaea для macOS

Release-сборка создаёт подписанный Developer ID пакет `deploy_mac/Standalone/Pangaea-desktop.pkg`. После успешной нотариализации и stapling создаётся `Pangaea-desktop-notarized.pkg`; исходный пакет сохраняется. App Store-пакет передаётся через App Store Connect и этой процедуре не подвергается.

## Требования

- Apple Silicon Mac с Xcode Command Line Tools.
- Apple Developer Program Team ID `4PGXCAZDT5`.
- Keychain identity `Developer ID Application: AMT corporation S.R.L. (4PGXCAZDT5)` с private key.
- Keychain identity `Developer ID Installer: AMT corporation S.R.L. (4PGXCAZDT5)` с private key.
- Локальный профиль `AMT-Notarization` для `notarytool`.

Проверить инструменты и identities:

```bash
xcrun --find notarytool
xcrun --find stapler
security find-identity -v -p codesigning
security find-identity -v
```

Первая проверка identities должна содержать Developer ID Application; полный список — Developer ID Installer. Apple Distribution identity их не заменяет.

## Профиль notarytool

```bash
xcrun notarytool history --keychain-profile "AMT-Notarization"
```

Если профиля нет, создай app-specific password в [Apple Account](https://account.apple.com/) и сохрани его в Keychain. Пароль не должен попадать в историю shell:

```bash
printf "App-specific password: "
read -s NOTARY_PASSWORD
printf "\\n"
xcrun notarytool store-credentials "AMT-Notarization" \\
  --apple-id "APPLE_ID_EMAIL" \\
  --team-id "4PGXCAZDT5" \\
  --password "$NOTARY_PASSWORD"
unset NOTARY_PASSWORD
```

Замени `APPLE_ID_EMAIL` адресом Apple Account, входящего в Developer Team. Профиль хранится локально в Keychain. Не сохраняй пароль, API key или экспорт Keychain в репозитории.

## Отправка пакета

```bash
cd deploy_mac/Standalone
bash ../check_package_signing.sh Pangaea-desktop.pkg standalone
cp -f Pangaea-desktop.pkg Pangaea-desktop-notarized.pkg
xcrun notarytool submit Pangaea-desktop-notarized.pkg \\
  --keychain-profile "AMT-Notarization" \\
  --wait
```

Продолжай только при статусе `Accepted`. Сохрани Submission ID из вывода. Если Apple отклонила пакет, получи отчёт:

```bash
xcrun notarytool log "SUBMISSION_ID" \\
  --keychain-profile "AMT-Notarization" \\
  developer_log.json
```

Исправь причину, создай новый Release-пакет и повтори отправку. Не выполняй stapling для отправки со статусом, отличным от `Accepted`.

## Stapling и финальная проверка

Только после статуса `Accepted`:

```bash
xcrun stapler staple Pangaea-desktop-notarized.pkg
xcrun stapler validate Pangaea-desktop-notarized.pkg
pkgutil --check-signature Pangaea-desktop-notarized.pkg
spctl --assess --type install --verbose=4 Pangaea-desktop-notarized.pkg
```

Для распространения используй только `Pangaea-desktop-notarized.pkg`, если stapler validation, проверка подписи и Gatekeeper assessment завершились успешно.

## Секреты

Не добавляй в Git app-specific passwords, пароль Apple Account, API key `.p8`, private keys, экспорт Keychain или локальные credential-файлы.
