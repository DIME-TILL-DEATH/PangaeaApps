# Ручная нотариализация Pangaea для macOS

Эта процедура предназначена только для **Standalone-пакета**, который распространяется вне Mac App Store.

Release-сборка подписывает приложение сертификатом Developer ID Application, создаёт установочный пакет и подписывает его сертификатом Developer ID Installer. Нотариализация и stapling выполняются вручную после сборки.

Исходный подписанный пакет:

`deploy_mac/Standalone/Pangaea-desktop.pkg`

Готовый пакет после нотариализации:

`deploy_mac/Standalone/Pangaea-desktop-notarized.pkg`

Исходный пакет сохраняется без изменений. Для распространения используй notarized-пакет после успешного завершения всех финальных проверок.

> **App Store-пакет не нотариализируется этой процедурой.** Он подписывается Apple Distribution и передаётся через App Store Connect.

## 1. Краткая последовательность для каждого нового релиза

Используй этот раздел, если Mac уже настроен, сертификаты установлены, а профиль `AMT-Notarization` создан и проверен.

Из корня репозитория выполни:

```bash
cd deploy_mac/Standalone

# 1. Убедиться, что исходный пакет существует и его подпись корректна.
test -f Pangaea-desktop.pkg
bash ../check_package_signing.sh Pangaea-desktop.pkg standalone

# 2. Создать отдельную копию. Исходный пакет останется нетронутым.
cp -f Pangaea-desktop.pkg Pangaea-desktop-notarized.pkg

# 3. Отправить копию Apple и дождаться результата.
xcrun notarytool submit Pangaea-desktop-notarized.pkg \
  --keychain-profile "AMT-Notarization" \
  --wait
```

**Продолжай только если результат отправки — `Accepted`.** Если статус другой, перейди к разделу 7 и изучи отчёт Apple. Не выполняй stapling для отклонённой или ещё не принятой отправки.

После `Accepted` выполни:

```bash
# 4. Прикрепить ticket к пакету.
xcrun stapler staple Pangaea-desktop-notarized.pkg

# 5. Проверить ticket, подпись и Gatekeeper.
xcrun stapler validate Pangaea-desktop-notarized.pkg
pkgutil --check-signature Pangaea-desktop-notarized.pkg
spctl --assess --type install --verbose=4 Pangaea-desktop-notarized.pkg
```

Для распространения используй `Pangaea-desktop-notarized.pkg` только после успешного выполнения всех трёх проверок.

---

## 2. Постоянные сведения проекта

Эти значения уже известны и не требуют повторного поиска:

| Назначение | Значение |
|---|---|
| Developer name | `AMT corporation S.R.L.` |
| Team ID | `4PGXCAZDT5` |
| Application Bundle ID | `com.amtelectronics.pangaea-desktop` |
| Helper executable | `IrConverter` |
| Сертификат подписи приложения | `Developer ID Application: AMT corporation S.R.L. (4PGXCAZDT5)` |
| Сертификат подписи установщика | `Developer ID Installer: AMT corporation S.R.L. (4PGXCAZDT5)` |
| Профиль notarytool в Keychain | `AMT-Notarization` |
| Исходный подписанный пакет | `deploy_mac/Standalone/Pangaea-desktop.pkg` |
| Итоговый пакет | `deploy_mac/Standalone/Pangaea-desktop-notarized.pkg` |

Bundle ID чувствителен к регистру. Не изменяй его регистр.

## 3. Что должно быть настроено на Mac

Нужны:

- macOS с Xcode Command Line Tools;
- действующее членство Apple Developer Program для команды с Team ID `4PGXCAZDT5`;
- сертификат `Developer ID Application` с private key в Keychain;
- сертификат `Developer ID Installer` с private key в Keychain;
- учётные данные для Apple notarization, сохранённые в Keychain через `notarytool`.

Проверить наличие инструментов:

```bash
xcrun --find notarytool
xcrun --find stapler
xcrun --find codesign
xcrun --find productbuild
```

Проверить сертификат приложения, используемый командой `codesign`:

```bash
security find-identity -v -p codesigning
```

В списке должен присутствовать:

`Developer ID Application: AMT corporation S.R.L. (4PGXCAZDT5)`.

Сертификат установщика проверяется отдельно, без фильтра политики `codesigning`:

```bash
security find-identity -v
```

В полном списке действительных identities должен присутствовать:

`Developer ID Installer: AMT corporation S.R.L. (4PGXCAZDT5)`.

Это разные назначения сертификатов. Отсутствие Developer ID Installer в выводе `security find-identity -v -p codesigning` само по себе не означает проблему: этот фильтр не следует использовать как проверку сертификата установщика. Сертификат Apple Distribution относится к App Store-подписи и не заменяет Developer ID сертификаты для Standalone.

Если нужная identity отсутствует или не имеет соответствующего private key, восстанови сертификат и private key в Keychain. Окончательная проверка подписи установочного пакета выполняется после сборки в разделе 6.

## 4. Проверка и создание профиля notarytool

Профиль Keychain — локальная запись с учётными данными, которую `notarytool` использует для обращения к Apple. Его имя выбирается самостоятельно; оно не является Team ID, Bundle ID или идентификатором сертификата.

Для Pangaea используется имя:

```text
AMT-Notarization
```

Сначала проверь, есть ли профиль на текущем Mac и работают ли сохранённые в нём учётные данные:

```bash
xcrun notarytool history --keychain-profile "AMT-Notarization"
```

Если команда успешно обращается к Apple и показывает историю отправок (она может быть пустой), профиль готов к использованию. Переходи к разделу 6. Создавать новый пароль приложения или профиль не нужно.

Если команда сообщает:

```text
Error: No Keychain password item found for profile: AMT-Notarization
```

значит, локальной записи с таким именем нет. Создай app-specific password и сохрани credentials в Keychain:

1. Открой [Apple Account](https://account.apple.com/).
2. Перейди в **Sign-In and Security → App-Specific Passwords**.
3. Создай новый пароль приложения, например с названием `AMT-Notarization`.
4. Сразу скопируй пароль и сохрани его в менеджере паролей: Apple показывает значение только один раз.
5. В Terminal выполни команды ниже. Укажи Apple Account, который входит в команду Developer Team с Team ID `4PGXCAZDT5`. Первая команда запросит пароль без отображения символов; сам пароль не попадёт в историю команд shell.

```bash
printf "App-specific password: "
read -s NOTARY_PASSWORD
printf "\n"
xcrun notarytool store-credentials "AMT-Notarization" \
  --apple-id "APPLE_ID_EMAIL" \
  --team-id "4PGXCAZDT5" \
  --password "$NOTARY_PASSWORD"
unset NOTARY_PASSWORD
```

Замени `APPLE_ID_EMAIL` адресом своего Apple Account. Не вставляй пароль приложения непосредственно в команду и не сохраняй его в файлах репозитория.

После создания профиля повтори проверку:

```bash
xcrun notarytool history --keychain-profile "AMT-Notarization"
```

Если профиль найден, но Apple возвращает ошибку авторизации или недостаточных прав, проверь, что этот Apple Account добавлен в Developer Team и имеет разрешение на notarization. App-specific password не обходит права команды; при отсутствии разрешения его должен выдать администратор команды.

Профиль хранится в Keychain этого Mac. На другом Mac или после сброса Keychain его нужно создать заново. Не записывай пароль, секретные значения или экспорт Keychain в репозиторий.

## 5. Выпуск Standalone-пакета

Выполни обычную macOS Release-сборку с включённым Release packaging. В ходе неё создаются и подписываются:

- приложение Pangaea сертификатом Developer ID Application с Hardened Runtime;
- helper executable `IrConverter` с Developer ID Application и Hardened Runtime;
- установочный пакет сертификатом Developer ID Installer.

После успешной сборки CMake копирует итоговый подписанный пакет сюда:

`deploy_mac/Standalone/Pangaea-desktop.pkg`

Если сборка завершилась ошибкой или пакет не был создан, не продолжай нотариализацию.

## 6. Проверка исходного пакета

Перейди в каталог:

```bash
cd deploy_mac/Standalone
```

Убедись, что пакет существует:

```bash
test -f Pangaea-desktop.pkg && echo "Package found"
```

Проверь подпись установщика штатным проектным скриптом:

```bash
bash ../check_package_signing.sh Pangaea-desktop.pkg standalone
```

Ожидаемый результат:

```text
check_package_signing (standalone): OK (Developer ID Installer: AMT corporation S.R.L. (4PGXCAZDT5))
```

Скрипт проверяет подпись пакета и ожидаемую identity Developer ID Installer. Если проверка не проходит, **не отправляй пакет Apple** — сначала исправь сборку или сертификат.

Дополнительно можно выполнить стандартную проверку macOS:

```bash
pkgutil --check-signature Pangaea-desktop.pkg
```

В выводе ожидается действительная подпись от:

`Developer ID Installer: AMT corporation S.R.L. (4PGXCAZDT5)`.

## 7. Отправка пакета и обработка результата Apple

Создай копию исходного пакета. Исходный `Pangaea-desktop.pkg` не изменяется:

```bash
cp -f Pangaea-desktop.pkg Pangaea-desktop-notarized.pkg
```

Отправь копию Apple и дождись завершения проверки:

```bash
xcrun notarytool submit Pangaea-desktop-notarized.pkg \
  --keychain-profile "AMT-Notarization" \
  --wait
```

При успехе статус должен быть:

```text
Accepted
```

Сохрани **Submission ID** из вывода. Он понадобится для получения подробного отчёта.

Если статус не `Accepted` (например, `Invalid`), получи отчёт, подставив Submission ID:

```bash
xcrun notarytool log "SUBMISSION_ID" \
  --keychain-profile "AMT-Notarization" \
  developer_log.json
```

Открой `developer_log.json` и изучи сообщения об ошибках. Исправь причину в приложении или сборке, создай новый подписанный пакет и повтори процедуру. Не выполняй stapling для отправки со статусом, отличным от `Accepted`.

Историю отправок можно посмотреть так:

```bash
xcrun notarytool history --keychain-profile "AMT-Notarization"
```

## 8. Stapling и финальные проверки

Выполняй этот раздел **только после статуса `Accepted`**.

Прикрепи notarization ticket к пакету:

```bash
xcrun stapler staple Pangaea-desktop-notarized.pkg
```

Проверь ticket:

```bash
xcrun stapler validate Pangaea-desktop-notarized.pkg
```

Повторно проверь подпись установщика:

```bash
pkgutil --check-signature Pangaea-desktop-notarized.pkg
```

Проверь пакет через Gatekeeper:

```bash
spctl --assess --type install --verbose=4 Pangaea-desktop-notarized.pkg
```

Все три проверки должны завершиться успешно. Если любая из них завершается ошибкой, не распространяй пакет до выяснения причины.

Для распространения используй **только** `Pangaea-desktop-notarized.pkg`. Исходный `Pangaea-desktop.pkg` остаётся подписанным пакетом до нотариализации и сохраняется для повторной процедуры и диагностики.

## 9. Секреты и безопасность

Не добавляй в Git:

- app-specific password;
- пароль Apple Account;
- файл API key `.p8` и его содержимое;
- private keys, секретные значения или экспорт Keychain;
- локальные credential-файлы.

В репозитории хранятся только эта инструкция и постоянные несекретные сведения о продукте и команде. Сам профиль `AMT-Notarization` хранится локально в Keychain.
