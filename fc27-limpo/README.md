# EA FC 27 Limpo — Instalador

Instalador simples para Windows que deixa o **EA SPORTS FC 27** com uma configuração de vídeo limpa e com a frequência (Hz) certa do seu monitor.

A ideia é simples: o jogo às vezes muda sozinho o arquivo de configuração `fcsetup.ini` (troca a frequência, sai da tela cheia, etc.). Este instalador guarda uma **cópia limpa** desse arquivo (o "arquivo mestre") e cria atalhos na Área de Trabalho. Toda vez que você abre o jogo por esses atalhos, o computador:

1. coloca o monitor principal na resolução e na frequência escolhidas;
2. copia o arquivo mestre limpo por cima do `fcsetup.ini`;
3. abre o EA SPORTS FC 27;
4. quando você fecha o jogo, copia o arquivo mestre limpo de novo, para a próxima partida começar limpa.

Não usa Lossless Scaling e não instala nenhum programa que fica ligado junto com o Windows. Não precisa editar nenhum arquivo: é só escolher e clicar em **Instalar**.

---

## 1. Como baixar

1. Abra a página do projeto no GitHub e clique em **Releases** (lado direito).
2. Na versão mais recente, clique em **EA-FC27-Limpo-Instalador.exe** para baixar.
3. Guarde o arquivo em uma pasta fácil, como a Área de Trabalho ou Downloads.

## 2. A tela azul do Windows (SmartScreen)

Como este é um programa gratuito e novo, sem certificado digital pago, o Windows pode mostrar uma tela azul dizendo **"O Windows protegeu o computador"**. Isso é normal para programas pequenos publicados no GitHub. Se você confia na origem do arquivo:

1. Clique em **Mais informações**.
2. Clique em **Executar assim mesmo**.

O instalador não pede senha de administrador e não mexe em nada fora das pastas explicadas abaixo.

## 3. Como instalar

1. Feche o EA SPORTS FC 27, se ele estiver aberto.
2. Dê dois cliques em **EA-FC27-Limpo-Instalador.exe**.
3. Confira a **pasta do jogo** (onde está o `FC27.exe`). O instalador procura sozinho nos lugares comuns da EA App, da Steam e da Epic Games, nos discos C:, D: e outros. Se não achar, clique em **Procurar...** e escolha a pasta onde está o `FC27.exe`.
4. Escolha a **resolução**. O instalador já marca a resolução que o seu monitor está usando agora.
5. Escolha a **frequência principal (Hz)**. O instalador já marca a frequência mais próxima da que o monitor está usando, e mostra um ✓ ao lado das frequências que o seu monitor informou aceitar. A lista vai de 60 Hz até 325 Hz: 60, 75, 100, 120, 144, 165, 180, 200, 240, 280, 300 e 325 Hz (mais qualquer outra que o seu monitor informar).
   - Se aparecer um aviso laranja dizendo que o monitor não mostrou aquela frequência, confira no manual do monitor antes. O aviso não impede a instalação.
6. (Opcional) Marque **"Criar também uma 2ª opção de frequência alternativa"** se quiser um segundo atalho com outra frequência. Exemplo: principal 144 Hz e alternativa 75 Hz.
7. Clique em **Instalar** e espere a mensagem **"Pronto! Instalação concluída."**

**Quer mais de uma frequência?** Você pode rodar o instalador de novo, quantas vezes quiser, escolhendo outra frequência. Cada nova instalação **adiciona** o novo atalho e o novo arquivo mestre, **sem apagar** os atalhos e arquivos das frequências que já estavam instaladas. Se você escolher uma frequência que já existe, só o atalho e o arquivo mestre dessa frequência são atualizados. Para remover tudo, use **Desinstalar** (veja a seção 6).

## 4. O que o instalador faz

Na pasta de dados do jogo, `%LOCALAPPDATA%\EA SPORTS FC 27`:

- guarda o seu `fcsetup.ini` original como `fcsetup.backup_original.ini` (só na primeira vez, para nunca perder o original);
- cria o arquivo mestre limpo `fcsetup.master_<Hz>hz.ini` (e o segundo, se você marcou a 2ª opção);
- aplica o mestre principal no `fcsetup.ini`.

O arquivo mestre usa a configuração limpa: tela cheia exclusiva (`FULLSCREEN = 1`, `WINDOWED_BORDERLESS = 0`), monitor principal (`FULLSCREEN_OUTPUT_INDEX = 0`), V-Sync desligado (`WAITFORVSYNC = 0`), resolução dinâmica desligada, escala de renderização 1.0, limite de FPS desligado, `NIS_AT_FULL_FPS = 1`, gráficos no mínimo e a resolução e a frequência que você escolheu.

Na Área de Trabalho:

- cria a pasta **FC27 Limpo** com:
  - `Launch-FC27.ps1` — o programa que os atalhos usam para abrir o jogo limpo;
  - `Restaurar FC27 Master (<Hz>Hz).bat` — aplica o mestre manualmente, se precisar;
  - `Desinstalar FC27 Limpo.bat` — desinstala tudo;
- cria o atalho **FC 27 (<Hz>Hz Limpo)** (e o segundo atalho, se você marcou a 2ª opção).
- se você já tinha instalado antes, **mantém** os atalhos e arquivos mestres das outras frequências e adiciona os novos (a lista `atalhos.txt` dentro da pasta FC27 Limpo junta todos os atalhos instalados, para o desinstalador saber quais remover).

## 5. Como jogar

- Para jogar na frequência principal: dê dois cliques no atalho **FC 27 (<Hz>Hz Limpo)**.
- Para jogar na frequência alternativa (se criou): dê dois cliques no segundo atalho.
- Não abra o jogo pelo atalho antigo da EA App/Steam se quiser usar a configuração limpa. Use sempre os atalhos "Limpo".
- **Observação:** se você minimizar o jogo durante a partida, o Windows pode voltar o monitor para a configuração anterior. Evite minimizar o jogo enquanto joga.

## 6. Como desinstalar e voltar ao original

Use um destes jeitos:

- abra o instalador de novo e clique em **Desinstalar / Restaurar Original**; ou
- abra a pasta **FC27 Limpo** na Área de Trabalho e dê dois cliques em **Desinstalar FC27 Limpo.bat**.

Os dois devolvem o `fcsetup.ini` original (se havia backup), apagam os atalhos "Limpo", os arquivos mestres e a pasta "FC27 Limpo". O backup `fcsetup.backup_original.ini` fica guardado na pasta de dados do jogo, por segurança.

## 7. Opcional: ajuste da placa de vídeo AMD

O instalador **não** mexe na placa de vídeo, porque cada placa tem limites diferentes. Em algumas placas AMD, o clock cai quando o jogo fica leve, e isso pode dar sensação de controle pesado. Quem usa AMD pode, por conta própria, abrir o **AMD Software: Adrenalin Edition**, ir em **Desempenho → Ajustando**, ativar o ajuste fino da frequência/voltagem da GPU e testar valores com cuidado, sempre observando temperatura e estabilidade. Cada placa é diferente: não copie valores de outra placa sem testar. Mantenha desligados recursos que mexem no tempo de resposta, como V-Sync do driver, Radeon Chill, Radeon Boost e Enhanced Sync.

## 8. Para quem quer compilar

**No Linux (MinGW-w64):**

```sh
sudo apt-get install mingw-w64
./build.sh
```

**No Windows (Visual Studio):**

```bat
cd src
rc resources.rc
cl /O2 /MT /EHsc /utf-8 /DUNICODE /D_UNICODE main.cpp resources.res /Fe..\EA-FC27-Limpo-Instalador.exe /link /SUBSYSTEM:WINDOWS comctl32.lib shell32.lib ole32.lib shlwapi.lib uuid.lib advapi32.lib gdi32.lib user32.lib
```

**No GitHub:** o arquivo `.github/workflows/build-release.yml` compila o `.exe` automaticamente no Windows sempre que uma tag `v*` for enviada, e anexa o `.exe` na Release.

O programa é feito em C++ puro com a interface nativa do Windows (Win32). Não precisa instalar .NET nem nenhuma outra coisa.

## Aviso

Este é um projeto da comunidade, sem ligação com a Electronic Arts. EA SPORTS FC é marca da Electronic Arts. Use por sua conta e risco.

## Licença

MIT. Veja o arquivo [LICENSE](LICENSE).
