# AERO ESP — Free Fire 1.135.1 (external, somente leitura)

Reescrita do projeto `projetoBernzyModz` como **ESP externo read-only** + UI nova.
O daemon (`BKLKILL`) só faz `pread` em `/proc/<pid>/mem` (O_RDONLY): não escreve
memória do jogo, não usa `ptrace`, não injeta input, não liga aimbot.

## O que mudou

- `app/src/main/jni/src/Server.cpp` — daemon `espd`/`dkservice` reescrito do zero,
  ESP-only, com resolvedor de `libil2cpp.so`, cadeia `GameFacade` 1.135.1,
  lista de entidades, W2S, esqueleto, nick UTF-16, HP via PRIDataPool/ReplicationData, team check
  e distância máxima configuráveis por IPC. Aceita reconexão do cliente.
- `app/src/main/jni/src/Shared.h` — `Request`/`Response`/`PlayerData` novos.
- `app/src/main/jni/src/Client.cpp` / `Client.h` — `DrawESP` novo (caixa, preenchida,
  cantos, snapline topo/centro/base, nome, barra de vida, distância, esqueleto,
  contador, watermark `AERO ESP · FF 1.135.1`) e menu via JNI.
- `app/src/main/java/com/bernzy/Floater.java` — UI reescrita: painel dark com
  gradiente, abas em pílula, switches/sliders animados, bolha flutuante arrastável,
  indicador ONLINE/OFFLINE e watchdog de reconexão.
- `Socket/{Const.h,server.cpp,server.h,client.cpp,client.h}` — socket abstrato
  renomeado para `com.android.dscache` e corrigido (nome real, framing com limite
  de tamanho, reconexão, `CloseClient` separado de `Close`).
- `app/src/main/java/com/bernzy/Initialize.java` — mata daemon antigo por
  `dkservice` antes de subir o novo (evita instância duplicada).
- `app/src/main/java/com/bernzy/AccessRuntime.java` — key local `VINKRA2026`
  (comparação sem diferenciar maiúsculas, com `trim`), sem chamada ao servidor.
- `app/src/main/java/com/bernzy/LoginActivity.java` — splash abre a tela de
  login; VPN check removido; versão nativa `v1.135.1`.
- `app/build.gradle` — tasks `buildDaemon` + `generateDaemonHeader`: a cada build
  o `BKLKILL` é compilado via `ndk-build` e o `src/bklkill_bin.h` é regenerado.
  O header antigo (binário do cheat antigo) foi substituído por um `#error`
  de propósito, para nunca embutir o binário velho por engano.

## Como compilar (PC)

Requisitos:

1. JDK 11 (AGP 4.2.2 / Gradle 6.7.1 não rodam em JDK 17+).
2. Android SDK com `platforms;android-34` e `build-tools;34.0.0`.
3. Android NDK r27. `app/build.gradle` fixa `ndkVersion '27.3.13750724'`
   (r27d). Se o seu NDK for outro, ajuste essa linha ou instale a versão citada.

No `local.properties` (na raiz do projeto):

```properties
sdk.dir=/caminho/para/Android/Sdk
ndk.dir=/caminho/para/Android/Sdk/ndk/27.3.13750724
```

ou exporte `ANDROID_NDK_HOME` apontando para o NDK.

Build:

```bash
./gradlew assembleDebug
```

Saída: `app/build/outputs/apk/debug/app-debug.apk`.

Ordem das tasks (garantida no Gradle): `buildDaemon` → `generateDaemonHeader`
→ `externalNativeBuildDebug`. Se o NDK não for encontrado, o build falha com
mensagem explícita. Para buildar/regerar o header manualmente:

```bash
cd app/src/main/jni
$ANDROID_NDK_HOME/ndk-build -C . NDK_OUT=/tmp/dobj NDK_LIBS_OUT=/tmp/dlibs BKLKILL
# depois gere src/bklkill_bin.h (unsigned char BKLKILL[] + unsigned int BKLKILL_len)
```

> O header `src/bklkill_bin.h` atual contém `#error` de propósito: compile pelo
> Gradle para gerá-lo. Não reutilize o header antigo.

## Instalar e usar (sem root? não — precisa root)

1. `adb install -r app/build/outputs/apk/debug/app-debug.apk`
2. Abra o app e conceda "Exibir sobre outros apps". Na tela de login digite a
   key local **`VINKRA2026`** (validação 100% offline em `AccessRuntime`).
   Depois toque em **INICIAR**.
3. O app sobe o daemon via `su` (memfd + `/proc/<pid>/fd/<n>`), cria a bolha
   **AERO**. Toque na bolha para abrir o painel; arraste pela barra do topo.
4. Ligue "Ativar ESP" e as features desejadas.

Builds `release`/`shell` exigem assinatura oficial (`AppIntegrity`); use `debug`
para teste ou configure `signing.properties` e sua própria chave.

## Pontos que NÃO foram validados em partida

Tudo abaixo veio do `offsets.txt` (1.135.1, Rev. 2) / `dump.cs`, mas não foi
verificado rodando numa partida real:

- Cadeia `GameFacade` (`base + 0xA97B770 → +0xB8 → +0x8 → +0x90 → +0xD8`).
- `PL_Dead` (`+0x7C`), `PL_Team` (`+0x4A8`), `PL_Nick` (`+0x508`),
  e offsets dos transforms (`+0x748`, `+0x758..0xAA0`).
- Leitura hierárquica do `Transform` (`TF_Object 0x10`, `TF_Matrix 0x38`,
  `TF_Index 0x40`, `MX_List 0x18`, `MX_Indices 0x20`, stride `0x30`).
- Cadeia de HP herdada (`player+0x70 → +0x10 → +0x20 → +0x18 u16`).
- Heurística de jogador local: "entidade não morta mais próxima da câmera
  (≤8 m)". Se falhar, o ESP mostra todos e o team check não filtra o próprio time.
- Matriz de view em `GameFacade+0x80` e o W2S (`WorldToScreen`); se os boxes
  aparecerem espelhados/deslocados, é aí que se ajusta.
- Leitura de `/proc/<pid>/mem` sob KernelSU/SELinux: o daemon roda em `su`, mas
  se abrir o mem do `com.dts.freefireth` for negado, `logcat -s espd` mostra
  `libil2cpp.so base not found` ou o `AttachProcess` não loga `attached`.
  Teste no dispositivo: `su -c 'cat /proc/<pid>/maps | grep il2cpp'`.

## Anti-ban

- Sem escrita na memória do jogo, sem ptrace, sem hooks, sem input sintético.
- Nome do socket e nome do processo (`dkservice`) não usam strings do cheat antigo.
- Isso reduz a superfície, mas **não é garantia de "não detecção"**: detecção é
  função da build do anti-cheat em uso.
- A validação de key agora é local (`VINKRA2026`), sem chamada ao servidor e
  sem bloqueio de VPN. `BernzyLicenseClient` ficou como código morto.

## Limpeza

Arquivos legados não referenciados pelo `Android.mk` (`Server.h`, `offsets.h`,
`OffsetsFFNormal.h`, `KernelDriver.h`, `functions/`, `DrawEsp.h` etc.) continuam
na árvore apenas como histórico; não entram em nenhum binário. O código que eles
continham (escrita/aimbot) não é compilado.

## Cadeia confirmada em partida (30/12/2026)

- Jogo atual: `[[base+0xA97B770]+0xB8][0]` (`FrontEndGame` no lobby, `EIJPMNHLIFK` em partida).
- `m_Match = game+0x90`; local = `m_Match+0xD8`; players = `Dictionary` em `m_Match+0x128`
  (`entries +0x18`, `count +0x20`, dados `+0x20`, stride `0x28`, player `+0x20`).
- HP: `player+0x70` -> `+0x10` (`m_Datas[]`) -> `ReplicationData` (u16 em `+0x18`; var 0 = HP, 1 = HP max).
- Câmera: `game+0xE0` -> `+0x20` -> `+0x10` nativo -> view `+0x80`, proj `+0xC0` (VP = view * proj).
- Ossos: campos `0x748..0xAA0` são `ADMNGLOGIDL` (`ITransformNode`); Transform real em `+0x10`.
- Pendente de teste em jogo: leitura de posição via Transform nativo e W2S (validar se aparecer bug).
