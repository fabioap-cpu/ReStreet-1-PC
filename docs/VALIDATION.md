# Validação da versão 0.1.0

Testes em 6 de dezembro de 2026, Windows 11, Ryzen 7 5800X3D, RX 6800 XT e 16 GB de RAM.

- Menus, gameplay, controlos, pausa e retoma exercitados com o utilizador; a corrupção de paletas nos menus foi corrigida.
- FSR inicializado na GPU AMD; execução mantida a 60 FPS e sem frames interpolados. DLSS e XeSS não foram validados fisicamente nesta GPU.
- Release verificado por lista explícita de ficheiros: sem jogo, ISO, XBE, DLL recompilada, código gerado, saves ou capturas.
- Primeiro arranque testado numa pasta separada, inicialmente sem FIFAStreet.dll. O utilizador forneceu localmente a sua ISO. As ferramentas do pacote geraram uma DLL de 10 461 184 bytes, o port inicializou Direct3D 12 e terminou com exit code 0, sem novas exceções. Tempo total observado: 32,16 s.
- Esta cópia de teste e os seus artefactos derivados do jogo não fazem parte do release nem do repositório.

São testes de integração e sessões curtas. Não comprovam estabilidade de todo o jogo, de todos os modos/estádios ou de sessões prolongadas.