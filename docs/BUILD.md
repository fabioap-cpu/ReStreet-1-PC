# Build e release

## Compilar

1. Instala Visual Studio 2022/Build Tools com Desktop development with C++, Windows SDK, Clang e CMake/Ninja. LLVM independente também é suportado; esta versão foi compilada com Clang 22.
2. Coloca `default.xbe` da tua cópia USA em `assets/default.xbe`. Mantém os dados do jogo junto dele para testar, ou usa uma ISO na configuração local de execução.
3. Executa `build.bat`. Os SDKs de upscaling são obtidos das fontes oficiais por `scripts/download-sdks.ps1` se estiverem em falta.
4. Os executáveis ficam em `out/build/release`.

`config/game.toml` já inclui os mapeamentos manuais deste título. Não o substituas por uma nova análise automática sem preservar essas correções.

Dependências fixadas: Zydis 4.1.1, toml++ 3.4.0, Dear ImGui 1.91.0 e SDL 3.4.16. SDKs: DLSS 310.9.1, FidelityFX 2.3.0 e XeSS 3.0.2.

## Empacotar

Depois de compilar:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File scripts/package-release.ps1 -Version 0.1.0
python scripts/verify-distribution.py dist/ReStreet-1-PC-v0.1.0-win64 --kind release
```

O script copia apenas o host, o configurador, ferramentas de preparação, DLLs redistribuíveis, avisos e configuração padrão. Não copia `FIFAStreet.dll`, `compiler/work`, `generated`, jogo, logs ou saves. O ZIP fica em `dist`.

`-BuildDirectory` e `-VendorDirectory` podem apontar para builds/SDKs locais previamente preparados. Uma pasta de destino existente não é apagada ou substituída automaticamente.

O ZIP contém `FIFAStreet.exe`, `FIFAStreetConfig.exe`, `compiler`, DLLs redistribuíveis, `licenses`, documentação e `assets/LEIA-ME.txt`.

`compiler/FIFAStreet.lib` é a biblioteca de importação das funções exportadas pelo host Windows; não é a DLL recompilada do jogo. `FIFAStreet.dll` é criada localmente a partir do executável Xbox do utilizador.

## Dados locais

A primeira preparação escreve fontes/objetos em `compiler/work` e a DLL do título junto ao `.exe`. Esses ficheiros, `assets`, `hdd`, `logs` e `CrashDumps` devem continuar locais e estão excluídos do Git.

O verificador recusa nomes/extensões do jogo, código gerado e pastas privadas/de desenvolvimento. As verificações não substituem a revisão da lista de ficheiros antes de publicar.
