# Proveniência e avisos

- SDK original: TGP482, [XboxXBERecomp](https://github.com/TGP482/XboxXBERecomp), MIT. Checkout de referência: `4a07436b53b8b7ce2a9b06b0f06f6f14fdf48294`.
- SDK de renderização e integração de referência: Otavix, [fifa-street-2-pc](https://github.com/otavix010/fifa-street-2-pc), MIT. Snapshot de origem: `41295d8d350aa547e8b32e7e431461479fd627bc`.
- `sdk` é uma cópia adaptada; não é uma cópia sem alterações do upstream.
- Adaptações ReStreet 1 PC: configuração de FIFA Street 1, mapeamentos SetBackBufferScale/BeginPush/EndPush/SetPalette, teclado específico, opções gráficas nos menus APT, F10, ritmo fixo de 60 FPS e publicação sem ficheiros do jogo.
- SetBackBufferScale permite o arranque de FIFA Street 1 no SDK de renderização. A seleção de paletas P8 corrige os menus.
- DLSS/FSR/XeSS são obtidos separadamente de fontes oficiais, não são incluídos no código-fonte. DLLs redistribuíveis e avisos acompanham o release.
- This software contains source code provided by NVIDIA Corporation.
- LLVM/Clang: Apache-2.0 com LLVM Exceptions; licença acompanha as ferramentas.
- Microsoft Visual C++ Runtime: componentes redistribuíveis do Visual Studio; não estão abrangidos pela licença MIT do projeto.

Não são distribuídos código gerado do jogo, executáveis Xbox, ISOs, chaves, recursos ou gravações. Endereços e hashes de identificação em `config` são metadados necessários à integração.
