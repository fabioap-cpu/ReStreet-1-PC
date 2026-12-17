# ReStreet 1 PC

Port experimental de **FIFA Street (Xbox original)** para Windows x64, por recompilação estática.

**O jogo não está incluído.** O repositório e os ZIPs de release não contêm ISO, XBE, assets, saves nem a DLL com o código recompilado do jogo. Precisas da tua própria cópia. O executável prepara o código localmente no primeiro arranque.

## Instalar

1. Descarrega o ZIP para Windows na [página de releases](https://github.com/fabioap-cpu/ReStreet-1-PC/releases).
2. Extrai **todo o ZIP** para uma pasta com permissões de escrita. Mantém `compiler` e as DLLs que acompanham os executáveis.
3. Coloca a tua ISO na pasta `assets`, ou os ficheiros extraídos do disco, incluindo `default.xbe` e a pasta `data`.
4. Abre `FIFAStreet.exe`. No primeiro arranque, aguarda a preparação local e carrega em **Iniciar** quando terminar.
5. Abre **Options → Graphics** no menu principal ou na pausa da partida.

Não é necessário instalar Visual Studio para usar o release: as ferramentas de preparação acompanham o ZIP. Não copies uma `FIFAStreet.dll` de outra versão: o port gera-a a partir da tua cópia.

## Versão do jogo

| Campo | Valor |
| --- | --- |
| Jogo | FIFA Street (USA), Xbox original |
| Title ID | `45410072` |
| XDK | 5849 |
| SHA-1 de `default.xbe` | `739a2fdb2bacee23b92726cc3b3b18b9f83cf664` |

Outras regiões/revisões não foram validadas. O port verifica o executável encontrado.

## Gráficos

- **60 FPS originais**, sem interpolação e sem aumento do limite de FPS.
- Resoluções selecionáveis até 3840 × 2160, escala de renderização e modos janela, sem bordas e ecrã inteiro.
- Filtragem anisotrópica, V-Sync e opção de VRR num monitor compatível.
- Antialiasing/upscaling FSR, DLSS e XeSS. DLSS requer hardware NVIDIA RTX compatível.
- Em **Options**, escolhe **Graphics** com A ou Espaço. Usa cima e baixo para percorrer as duas páginas e esquerda e direita para alterar o valor. B ou Backspace regressa à lista anterior.
- Os ajustes são guardados em `settings.toml`. A escala manual aplica-se com AA temporal desligado. Com AA temporal ativo, o modo de qualidade determina a resolução interna. A nitidez é específica do FSR.
- **Player Shadows** controla as sombras dinâmicas dos jogadores e **Ball Trail** controla o rasto da bola. A iluminação do campo mantém-se.
- O jogo carrega as extensões de menu em memória para os ficheiros APT originais da versão USA. Os ficheiros do disco permanecem intactos.
- **F10** mostra/esconde o indicador de FPS.

FSR foi inicializado e testado numa Radeon RX 6800 XT. DLSS e XeSS estão integrados, mas não foram validados em todas as combinações de GPU/driver. A resolução e a escala alteram a qualidade/carga de renderização, mantendo o ritmo do jogo.

## Controlos

SDL3 fornece suporte a comandos Xbox e PlayStation, analógicos, gatilhos, hot-plug e vibração. Cada modelo/ligação ainda não foi testado de forma exaustiva. Os ícones são os da Xbox.

| Teclado | Comando Xbox |
| --- | --- |
| Enter / Esc | Start / pausa |
| Espaço / K | A |
| Backspace / L | B |
| J / I | X / Y |
| Setas | D-pad |
| WASD | Analógico esquerdo |
| Shift / Ctrl | Gatilho direito / esquerdo |
| Q / E | Branco / preto |

O teclado corresponde à porta 1. O analógico direito ainda não tem mapeamento nesta disposição de teclado; usa um comando para todos os controlos analógicos. Ao perder foco, as teclas são libertadas.

## Requisitos e estado

Windows 10/11 de 64 bits, GPU com Direct3D 12 e CPU x86-64-v2/SSE4.2. Reserva espaço e memória para a preparação inicial. Testado em Windows 11 com Ryzen 7 5800X3D, RX 6800 XT e 16 GB de RAM.

Menus, carregamento de uma partida, gameplay, controlos e pausa foram exercitados em sessões curtas. A corrupção de cores dos menus foi corrigida. O port continua experimental: isto não constitui validação de todos os modos, estádios, gravações ou sessões longas. Logs e saves são criados localmente junto ao executável.

## Compilar

Ver [instruções de build e empacotamento](docs/BUILD.md). A integração está em `src`, os menus em `src/game/movie.cpp` e `src/common/graphics.cpp`, os metadados em `config` e o SDK adaptado em `sdk`.

O C++ gerado a partir do jogo fica em `generated` e nunca deve ser publicado. Este projeto não recupera o código-fonte original de FIFA Street.

## Créditos e licenças

Baseado em [XboxXBERecomp](https://github.com/TGP482/XboxXBERecomp) e [fifa-street-2-pc](https://github.com/otavix010/fifa-street-2-pc). Ver [NOTICE.md](NOTICE.md).

O código usa MIT, preservando os avisos dos autores originais. As dependências mantêm as suas próprias licenças; consulta `sdk/THIRD_PARTY.txt` e os avisos do ZIP. FIFA Street e os recursos do jogo pertencem aos respetivos titulares. Projeto não oficial, sem afiliação à Electronic Arts.
