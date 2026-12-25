# Catálogo 0.4.0

163 recursos. Gerado pelo comando docs.

## audio.bass · Ajuste de graves

Ajuste de graves. Solicita a disponibilidade desta função, sem determinar sua intensidade.

Domínio portátil `{"type":"boolean"}`

## audio.controller_speaker · Volume do alto-falante do controle

Volume do alto-falante do controle. Fração da intensidade entre ausência (0) e máximo (1) na escala declarada.

Domínio portátil `{"type":"float","min":0,"max":1,"unit":"ratio"}`

## audio.description · Audiodescrição de cenas

Narração dos eventos visuais da cena, independente da leitura da interface.

Domínio portátil `{"type":"boolean"}`

## audio.description_volume · Volume da audiodescrição

Volume da audiodescrição. Fração da intensidade entre ausência (0) e máximo (1) na escala declarada.

Domínio portátil `{"type":"float","min":0,"max":1,"unit":"ratio"}`

## audio.dialogue · Volume de diálogo

Volume de diálogo. Fração da intensidade entre ausência (0) e máximo (1) na escala declarada.

Domínio portátil `{"type":"float","min":0,"max":1,"unit":"ratio"}`

## audio.dynamic_range · Faixa dinâmica de áudio

Controle da diferença entre sons fracos e fortes. Não implica filtro de frequências.

Domínio portátil `{"type":"boolean"}`

## audio.effects · Ajuste de efeitos sonoros

Ajuste de efeitos sonoros. Fração da intensidade entre ausência (0) e máximo (1) na escala declarada.

Domínio portátil `{"type":"float","min":0,"max":1,"unit":"ratio"}`

## audio.hyperacusis_filter · Filtro de frequências agudas para hiperacusia

Atenuação seletiva de frequências agudas. O pedido booleano não define intensidade nem garante conforto para um indivíduo.

Domínio portátil `{"type":"boolean"}`

## audio.impacts · Volume dos impactos

Volume dos impactos. Fração da intensidade entre ausência (0) e máximo (1) na escala declarada.

Domínio portátil `{"type":"float","min":0,"max":1,"unit":"ratio"}`

## audio.master · Volume geral

Volume geral. Fração da intensidade entre ausência (0) e máximo (1) na escala declarada.

Domínio portátil `{"type":"float","min":0,"max":1,"unit":"ratio"}`

## audio.menu_narration · Narração de menus

Leitura em voz alta dos controles, seleções e mensagens de menus. A cobertura de outros textos da tela é independente.

Domínio portátil `{"type":"boolean"}`

## audio.mono · Saída mono

Combina os canais de áudio para que a informação sonora esteja disponível em um único canal.

Domínio portátil `{"type":"boolean"}`

## audio.music · Volume musical

Volume musical. Fração da intensidade entre ausência (0) e máximo (1) na escala declarada.

Domínio portátil `{"type":"float","min":0,"max":1,"unit":"ratio"}`

## audio.narration_speed · Velocidade da narração

Velocidade da narração. Fator em relação ao valor original (1×).

Domínio portátil `{"type":"multiplier","unit":"x","min":0}`

## audio.narration_voice · Voz da narração

Voz da narração. Solicita a disponibilidade desta função, sem determinar sua intensidade.

Domínio portátil `{"type":"boolean"}`

## audio.narration_volume · Volume da narração

Volume da narração. Fração da intensidade entre ausência (0) e máximo (1) na escala declarada.

Domínio portátil `{"type":"float","min":0,"max":1,"unit":"ratio"}`

## audio.night_mode · Modo noturno com compressão da faixa dinâmica

Comprime a diferença entre sons fracos e fortes por um perfil noturno. A intensidade depende do jogo.

Domínio portátil `{"type":"boolean"}`

## audio.opponent_distance · Sinal de distância do oponente

Sinal sonoro que codifica distância, distinto do volume de efeitos de oponentes.

Domínio portátil `{"type":"boolean"}`

## audio.opponents · Volume dos carros adversários

Volume dos carros adversários. Fração da intensidade entre ausência (0) e máximo (1) na escala declarada.

Domínio portátil `{"type":"float","min":0,"max":1,"unit":"ratio"}`

## audio.screen_narration · Narração da interface

Leitura das informações visuais da interface. O escopo pode ir além dos menus.

Domínio portátil `{"type":"boolean"}`

## audio.tinnitus_reduction · Redução de zumbido simulado

Reduz ou remove o efeito de zumbido inserido na mixagem para simular uma reação a barulho intenso.

Domínio portátil `{"type":"boolean"}`

## audio.tires · Volume dos pneus

Volume dos pneus. Fração da intensidade entre ausência (0) e máximo (1) na escala declarada.

Domínio portátil `{"type":"float","min":0,"max":1,"unit":"ratio"}`

## audio.treble · Ajuste de agudos

Ajuste de agudos. Solicita a disponibilidade desta função, sem determinar sua intensidade.

Domínio portátil `{"type":"boolean"}`

## audio.ui · Volume da interface

Volume da interface. Fração da intensidade entre ausência (0) e máximo (1) na escala declarada.

Domínio portátil `{"type":"float","min":0,"max":1,"unit":"ratio"}`

## camera.bobbing · Oscilação vertical da câmera

Oscilação vertical da câmera. Fração da intensidade entre ausência (0) e máximo (1) na escala declarada.

Domínio portátil `{"type":"float","min":0,"max":1,"unit":"ratio"}`

Aliases camera.head_bobbing

## camera.follow_speed · Velocidade de acompanhamento

Velocidade de acompanhamento. Fração da intensidade entre ausência (0) e máximo (1) na escala declarada.

Domínio portátil `{"type":"float","min":0,"max":1,"unit":"ratio"}`

## camera.motion · Redução de movimento artificial da câmera

Solicita um controle geral de redução dos movimentos artificiais da câmera. A cobertura de tremor, balanço e oscilação exige declarações próprias.

Domínio portátil `{"type":"boolean"}`

## camera.motion_tunneling · Redução da visão periférica durante deslocamento rápido

Restringe temporariamente a visão periférica durante deslocamentos para reduzir a sensação de movimento.

Domínio portátil `{"type":"boolean"}`

## camera.shake · Tremores da câmera

Intensidade de tremores adicionados à câmera. Zero desativa os tremores e um representa o máximo. Não inclui oscilação ao andar.

Domínio portátil `{"type":"float","min":0,"max":1,"unit":"ratio"}`

## camera.sway · Balanço lateral da câmera

Balanço lateral da câmera. Fração da intensidade entre ausência (0) e máximo (1) na escala declarada.

Domínio portátil `{"type":"float","min":0,"max":1,"unit":"ratio"}`

## combat.aim_assist · Assistência de mira

Assistência de mira. Solicita a disponibilidade desta função, sem determinar sua intensidade.

Domínio portátil `{"type":"boolean"}`

## combat.enemy_health · Redução da vida dos inimigos

Redução da vida dos inimigos. Solicita a disponibilidade desta função, sem determinar sua intensidade.

Domínio portátil `{"type":"boolean"}`

## combat.enemy_projectile_speed · Velocidade dos projéteis inimigos

Velocidade dos projéteis inimigos. Fator em relação ao valor original (1×).

Domínio portátil `{"type":"multiplier","unit":"x","min":0}`

## combat.immortality · Impedir a morte do personagem

Impedir a morte do personagem. Solicita a disponibilidade desta função, sem determinar sua intensidade.

Domínio portátil `{"type":"boolean"}`

## combat.incoming_damage · Redução do dano recebido

Redução do dano recebido. Solicita a disponibilidade desta função, sem determinar sua intensidade.

Domínio portátil `{"type":"boolean"}`

## combat.lock_duration · Duração da trava de alvo

Duração da trava de alvo. Duração em milissegundos.

Domínio portátil `{"type":"duration","min":0,"unit":"ms"}`

## combat.lock_on · Trava de alvo

Trava de alvo. Solicita a disponibilidade desta função, sem determinar sua intensidade.

Domínio portátil `{"type":"boolean"}`

## combat.melee_magnetism · Aproximação assistida em ataques corpo a corpo

Aproximação assistida em ataques corpo a corpo. Solicita a disponibilidade desta função, sem determinar sua intensidade.

Domínio portátil `{"type":"boolean"}`

## combat.one_hit_kill · Derrotar inimigos com um golpe

Derrotar inimigos com um golpe. Solicita a disponibilidade desta função, sem determinar sua intensidade.

Domínio portátil `{"type":"boolean"}`

## combat.one_hit_stagger · Quebrar postura com um golpe

Quebrar postura com um golpe. Solicita a disponibilidade desta função, sem determinar sua intensidade.

Domínio portátil `{"type":"boolean"}`

## combat.outgoing_damage · Ajuste do dano causado

Ajuste do dano causado. Fator em relação ao valor original (1×).

Domínio portátil `{"type":"multiplier","unit":"x","min":0}`

## combat.perfect_dodge_window · Janela de tempo para esquiva perfeita

Janela de tempo para esquiva perfeita. Duração em milissegundos.

Domínio portátil `{"type":"duration","min":0,"unit":"ms"}`

## combat.stagger_strength · Intensidade da quebra de postura

Intensidade da quebra de postura. Solicita a disponibilidade desta função, sem determinar sua intensidade.

Domínio portátil `{"type":"boolean"}`

## combat.vehicle_aim · Mira assistida em veículos

Mira assistida em veículos. Solicita a disponibilidade desta função, sem determinar sua intensidade.

Domínio portátil `{"type":"boolean"}`

## communication.speech_to_text · Transcrição do chat de voz

Transcrição do chat de voz. Solicita a disponibilidade desta função, sem determinar sua intensidade.

Domínio portátil `{"type":"boolean"}`

## communication.text_to_speech · Leitura do chat de texto

Leitura do chat de texto. Solicita a disponibilidade desta função, sem determinar sua intensidade.

Domínio portátil `{"type":"boolean"}`

## driving.abs · Freios ABS configuráveis

Freios ABS configuráveis. Solicita a disponibilidade desta função, sem determinar sua intensidade.

Domínio portátil `{"type":"boolean"}`

## driving.automatic_braking · Frenagem automática

O jogo aciona os freios sem entrada do jogador. Não equivale a ABS.

Domínio portátil `{"type":"boolean"}`

## driving.automatic_steering · Direção automática

O jogo assume o esterçamento. Uma correção leve da trajetória não é equivalente.

Domínio portátil `{"type":"boolean"}`

## driving.autopilot · Condução automática até o destino

Conduz o veículo ao destino integrando navegação e controle da trajetória. Especificar quais trajetos e ações exigem intervenção.

Domínio portátil `{"type":"boolean"}`

## driving.braking · Frenagem assistida

Permite assistência à frenagem. A necessidade de acionar o freio depende do grau de intervenção.

Domínio portátil `{"type":"boolean"}`

## driving.damage · Redução dos danos do veículo

Redução dos danos do veículo. Solicita a disponibilidade desta função, sem determinar sua intensidade.

Domínio portátil `{"type":"boolean"}`

## driving.fuel · Consumo de combustível configurável

Consumo de combustível configurável. Solicita a disponibilidade desta função, sem determinar sua intensidade.

Domínio portátil `{"type":"boolean"}`

## driving.racing_line · Trajetória recomendada na pista

Trajetória recomendada na pista. Solicita a disponibilidade desta função, sem determinar sua intensidade.

Domínio portátil `{"type":"boolean"}`

## driving.shifting · Troca automática de marchas

Troca automática de marchas. Solicita a disponibilidade desta função, sem determinar sua intensidade.

Domínio portátil `{"type":"boolean"}`

## driving.speed_limiter · Limitador de velocidade adaptativo

Limitador de velocidade adaptativo. Solicita a disponibilidade desta função, sem determinar sua intensidade.

Domínio portátil `{"type":"boolean"}`

## driving.stability · Controle de estabilidade

Controle de estabilidade. Solicita a disponibilidade desta função, sem determinar sua intensidade.

Domínio portátil `{"type":"boolean"}`

## driving.steering · Assistência de direção

Permite assistência na direção, inclusive correções parciais. Não especifica se o jogador precisa comandar o volante.

Domínio portátil `{"type":"boolean"}`

## driving.tire_wear · Desgaste dos pneus configurável

Desgaste dos pneus configurável. Solicita a disponibilidade desta função, sem determinar sua intensidade.

Domínio portátil `{"type":"boolean"}`

## driving.traction · Controle de tração

Controle de tração. Solicita a disponibilidade desta função, sem determinar sua intensidade.

Domínio portátil `{"type":"boolean"}`

## gameplay.ai_aggression · Limite de agressividade dos adversários

Limite de agressividade dos adversários. Solicita a disponibilidade desta função, sem determinar sua intensidade.

Domínio portátil `{"type":"boolean"}`

## gameplay.ai_difficulty · Dificuldade da inteligência artificial

Dificuldade da inteligência artificial. Solicita a disponibilidade desta função, sem determinar sua intensidade.

Domínio portátil `{"type":"boolean"}`

## gameplay.assist_achievements · Conquistas disponíveis com assistência

Conquistas disponíveis com assistência. Solicita a disponibilidade desta função, sem determinar sua intensidade.

Domínio portátil `{"type":"boolean"}`

## gameplay.assist_mid_session · Ajustes de assistência durante a partida

Ajustes de assistência durante a partida. Solicita a disponibilidade desta função, sem determinar sua intensidade.

Domínio portátil `{"type":"boolean"}`

## gameplay.assist_presets · Perfis de assistência

Oferece conjuntos de ajustes de assistência aplicáveis em grupo. Não define os efeitos individuais nem a reversibilidade.

Domínio portátil `{"type":"boolean"}`

## gameplay.auto_stand · Levantar ao iniciar corrida

Levantar ao iniciar corrida. Solicita a disponibilidade desta função, sem determinar sua intensidade.

Domínio portátil `{"type":"boolean"}`

## gameplay.manual_save · Salvamento manual

Salvamento manual. Solicita a disponibilidade desta função, sem determinar sua intensidade.

Domínio portátil `{"type":"boolean"}`

## gameplay.movement_speed · Velocidade padrão de deslocamento

Velocidade padrão de deslocamento. Fator em relação ao valor original (1×).

Domínio portátil `{"type":"multiplier","unit":"x","min":0}`

## gameplay.pause · Pausa durante a partida

Pausa durante a partida. Solicita a disponibilidade desta função, sem determinar sua intensidade.

Domínio portátil `{"type":"boolean"}`

## gameplay.power_recovery · Velocidade de recuperação de energia

Velocidade de recuperação de energia. Fator em relação ao valor original (1×).

Domínio portátil `{"type":"multiplier","unit":"x","min":0}`

## gameplay.rewind · Retroceder e retomar a partida

Retroceder e retomar a partida. Solicita a disponibilidade desta função, sem determinar sua intensidade.

Domínio portátil `{"type":"boolean"}`

## gameplay.simplified_minigames · Minijogos simplificados

Minijogos simplificados. Solicita a disponibilidade desta função, sem determinar sua intensidade.

Domínio portátil `{"type":"boolean"}`

## gameplay.skip_sequence · Pular sequência difícil

Pular sequência difícil. Solicita a disponibilidade desta função, sem determinar sua intensidade.

Domínio portátil `{"type":"boolean"}`

## gameplay.speed · Ajuste da velocidade do jogo

Velocidade da simulação relativa ao tempo normal. 0,5 representa metade da velocidade. Não é a velocidade do personagem.

Domínio portátil `{"type":"multiplier","unit":"x","min":0}`

## graphics.apply_without_restart · Aplicar gráficos sem reiniciar

Permite que as alterações gráficas entrem em vigor sem encerrar e abrir o jogo. Use suporte parcial se apenas parte dos controles tiver sido confirmada. Os campos requiresRestart de cada ajuste informam os limites conhecidos.

Domínio portátil `{"type":"boolean"}`

## graphics.in_game_menu · Menu gráfico dentro do jogo

Permite consultar e alterar opções gráficas no próprio jogo. Uma ferramenta externa de inicialização sozinha não atende ao pedido.

Domínio portátil `{"type":"boolean"}`

## graphics.screenshot_comparison · Comparação visual de opções gráficas

Mostra imagens identificadas da mesma cena para comparar valores de um único efeito antes de aplicar a mudança. A prévia não comprova que o jogo aceita aplicar a opção sem reiniciar.

Domínio portátil `{"type":"boolean"}`

## hud.center_dot · Ponto central permanente

Ponto central permanente. Solicita a disponibilidade desta função, sem determinar sua intensidade.

Domínio portátil `{"type":"boolean"}`

## hud.controller_icons · Seleção dos ícones de botões do controle

Seleção dos ícones de botões do controle. Solicita a disponibilidade desta função, sem determinar sua intensidade.

Domínio portátil `{"type":"boolean"}`

## hud.map · Mapa configurável

Mapa configurável. Solicita a disponibilidade desta função, sem determinar sua intensidade.

Domínio portátil `{"type":"boolean"}`

## hud.marker_size · Tamanho dos marcadores no mundo

Tamanho dos marcadores no mundo. Classe ordinal de tamanho. Não implica uma altura física ou equivalência em pixels.

Domínio portátil `{"type":"enum","options":["small","medium","large","x_large","xx_large","xxx_large"]}`

## hud.minimap_size · Tamanho do minimapa

Tamanho do minimapa. Classe ordinal de tamanho. Não implica uma altura física ou equivalência em pixels.

Domínio portátil `{"type":"enum","options":["small","medium","large","x_large","xx_large","xxx_large"]}`

## hud.pit · Avisos dos boxes

Avisos dos boxes. Solicita a disponibilidade desta função, sem determinar sua intensidade.

Domínio portátil `{"type":"boolean"}`

## hud.projectile_path · Trajetória de arremesso

Trajetória de arremesso. Solicita a disponibilidade desta função, sem determinar sua intensidade.

Domínio portátil `{"type":"boolean"}`

## hud.proximity · Setas de proximidade

Setas de proximidade. Solicita a disponibilidade desta função, sem determinar sua intensidade.

Domínio portátil `{"type":"boolean"}`

## hud.reticle_opacity · Opacidade da mira

Opacidade da mira. Fração da intensidade entre ausência (0) e máximo (1) na escala declarada.

Domínio portátil `{"type":"float","min":0,"max":1,"unit":"ratio"}`

## hud.reticle_shape · Formato da retícula

Formato da retícula. Solicita a disponibilidade desta função, sem determinar sua intensidade.

Domínio portátil `{"type":"boolean"}`

## hud.reticle_size · Tamanho da retícula

Tamanho da retícula. Classe ordinal de tamanho. Não implica uma altura física ou equivalência em pixels.

Domínio portátil `{"type":"enum","options":["small","medium","large","x_large","xx_large","xxx_large"]}`

## hud.reticle_visibility · Visibilidade da mira

Visibilidade da mira. Solicita a disponibilidade desta função, sem determinar sua intensidade.

Domínio portátil `{"type":"boolean"}`

## hud.scale · Escala da interface

Escala da interface. Fator em relação ao valor original (1×).

Domínio portátil `{"type":"multiplier","unit":"x","min":0}`

## hud.speedometer · Formato do velocímetro

Formato do velocímetro. Solicita a disponibilidade desta função, sem determinar sua intensidade.

Domínio portátil `{"type":"boolean"}`

## hud.track_warning · Aviso de perigo na pista

Aviso de perigo na pista. Solicita a disponibilidade desta função, sem determinar sua intensidade.

Domínio portátil `{"type":"boolean"}`

## hud.units · Unidades de medida

Unidades de medida. Solicita a disponibilidade desta função, sem determinar sua intensidade.

Domínio portátil `{"type":"boolean"}`

## hud.vehicle_names · Nomes sobre os veículos

Nomes sobre os veículos. Solicita a disponibilidade desta função, sem determinar sua intensidade.

Domínio portátil `{"type":"boolean"}`

## hud.visibility · Visibilidade de componentes da interface

Visibilidade de componentes da interface. Solicita a disponibilidade desta função, sem determinar sua intensidade.

Domínio portátil `{"type":"boolean"}`

## hud.wrong_way · Aviso de sentido errado

Aviso de sentido errado. Solicita a disponibilidade desta função, sem determinar sua intensidade.

Domínio portátil `{"type":"boolean"}`

## input.adaptive_controller · Suporte ao Xbox Adaptive Controller

Suporte ao Xbox Adaptive Controller. Solicita a disponibilidade desta função, sem determinar sua intensidade.

Domínio portátil `{"type":"boolean"}`

## input.aim_curve · Curva de resposta da mira

Curva de resposta da mira. Solicita a disponibilidade desta função, sem determinar sua intensidade.

Domínio portátil `{"type":"boolean"}`

## input.aim_sensitivity · Sensibilidade da mira

Sensibilidade da mira. Solicita a disponibilidade desta função, sem determinar sua intensidade.

Domínio portátil `{"type":"boolean"}`

## input.deadzone · Zona morta configurável

Zona morta configurável. Fração da intensidade entre ausência (0) e máximo (1) na escala declarada.

Domínio portátil `{"type":"float","min":0,"max":1,"unit":"ratio"}`

## input.dialogue_haptics · Vibração de diálogos

Transforma a fala em sinais táteis sincronizados com o diálogo. A vibração de impacto genérica não satisfaz esta preferência.

Domínio portátil `{"type":"boolean"}`

## input.dpad_steering · Direção no direcional digital

Direção no direcional digital. Solicita a disponibilidade desta função, sem determinar sua intensidade.

Domínio portátil `{"type":"boolean"}`

## input.fishing_alternative · Alternativas à rotação do analógico na pesca

Alternativas à rotação do analógico na pesca. Solicita a disponibilidade desta função, sem determinar sua intensidade.

Domínio portátil `{"type":"boolean"}`

## input.focus_single_button · Ativar foco com um botão

Ativar foco com um botão. Solicita a disponibilidade desta função, sem determinar sua intensidade.

Domínio portátil `{"type":"boolean"}`

## input.full_remap · Remapeamento completo dos comandos

Permite reatribuir todas as ações jogáveis do dispositivo abrangido, inclusive as ações necessárias para progredir.

Domínio portátil `{"type":"boolean"}`

## input.hold_delay · Atraso para reconhecer uma pressão longa

Atraso para reconhecer uma pressão longa. Duração em milissegundos.

Domínio portátil `{"type":"duration","min":0,"unit":"ms"}`

## input.hold_instead_of_taps · Segurar em vez de repetir toques

Substitui uma sequência de apertos repetidos por uma pressão contínua. Alternar um estado com um toque é outro recurso.

Domínio portátil `{"type":"boolean"}`

## input.hold_multiplier · Redução do tempo de pressão

Fator de duração da pressão exigida em relação ao tempo original. Menor significa mais curta.

Domínio portátil `{"type":"multiplier","unit":"x","min":0}`

## input.hold_to_toggle · Alternância em vez de manter pressionado

Um toque ativa a ação até novo toque. Não equivale a trocar toques repetidos por uma pressão contínua.

Domínio portátil `{"type":"boolean"}`

## input.invert_x · Inverter eixo horizontal da câmera

Inverter eixo horizontal da câmera. Solicita a disponibilidade desta função, sem determinar sua intensidade.

Domínio portátil `{"type":"boolean"}`

## input.invert_y · Inverter eixo vertical da câmera

Inverter eixo vertical da câmera. Solicita a disponibilidade desta função, sem determinar sua intensidade.

Domínio portátil `{"type":"boolean"}`

## input.layouts · Layouts alternativos de controle

Layouts alternativos de controle. Solicita a disponibilidade desta função, sem determinar sua intensidade.

Domínio portátil `{"type":"boolean"}`

## input.left_handed · Layout para canhotos

Layout para canhotos. Solicita a disponibilidade desta função, sem determinar sua intensidade.

Domínio portátil `{"type":"boolean"}`

## input.look_sensitivity · Sensibilidade da câmera

Sensibilidade da câmera. Solicita a disponibilidade desta função, sem determinar sua intensidade.

Domínio portátil `{"type":"boolean"}`

## input.remap · Remapeamento de comandos disponíveis

Permite reatribuir comandos a controles físicos. Informar ações excluídas e dispositivos cobertos.

Domínio portátil `{"type":"boolean"}`

Aliases input.remapping

## input.single_stick · Jogabilidade com um analógico

Jogabilidade com um analógico. Solicita a disponibilidade desta função, sem determinar sua intensidade.

Domínio portátil `{"type":"boolean"}`

## input.swap_clutch · Troca de embreagem e freio de mão

Troca de embreagem e freio de mão. Solicita a disponibilidade desta função, sem determinar sua intensidade.

Domínio portátil `{"type":"boolean"}`

## input.swap_gears · Inversão dos comandos de troca de marcha

Inversão dos comandos de troca de marcha. Solicita a disponibilidade desta função, sem determinar sua intensidade.

Domínio portátil `{"type":"boolean"}`

## input.swap_sticks · Troca entre analógicos esquerdo e direito

Troca entre analógicos esquerdo e direito. Solicita a disponibilidade desta função, sem determinar sua intensidade.

Domínio portátil `{"type":"boolean"}`

Aliases input.stick_swap

## input.tap_multiplier · Multiplicador de toques

Multiplicador de toques. Fator em relação ao valor original (1×).

Domínio portátil `{"type":"multiplier","unit":"x","min":0}`

## input.toggle_aim · Alternar mira com um toque

Alternar mira com um toque. Solicita a disponibilidade desta função, sem determinar sua intensidade.

Domínio portátil `{"type":"boolean"}`

## input.toggle_interact · Alternar interação com um toque

Alternar interação com um toque. Solicita a disponibilidade desta função, sem determinar sua intensidade.

Domínio portátil `{"type":"boolean"}`

## input.toggle_nitro · Alternar nitro com um toque

Alternar nitro com um toque. Solicita a disponibilidade desta função, sem determinar sua intensidade.

Domínio portátil `{"type":"boolean"}`

## input.trigger_resistance · Resistência dos gatilhos adaptativos

Resistência dos gatilhos adaptativos. Fração da intensidade entre ausência (0) e máximo (1) na escala declarada.

Domínio portátil `{"type":"float","min":0,"max":1,"unit":"ratio"}`

## input.trigger_vibration · Vibração dos gatilhos adaptativos

Vibração dos gatilhos adaptativos. Fração da intensidade entre ausência (0) e máximo (1) na escala declarada.

Domínio portátil `{"type":"float","min":0,"max":1,"unit":"ratio"}`

## input.vibration · Ajuste ou desativação da vibração

Ajuste ou desativação da vibração. Fração da intensidade entre ausência (0) e máximo (1) na escala declarada.

Domínio portátil `{"type":"float","min":0,"max":1,"unit":"ratio"}`

## navigation.audio_guidance · Orientação por som

Pistas sonoras para seguir uma rota. Não implica direção automática.

Domínio portátil `{"type":"boolean"}`

## navigation.gps_tones · Avisos sonoros de curva

Avisos sonoros de curva. Solicita a disponibilidade desta função, sem determinar sua intensidade.

Domínio portátil `{"type":"boolean"}`

## navigation.gps_voice · Instruções de GPS faladas

Instruções de GPS faladas. Solicita a disponibilidade desta função, sem determinar sua intensidade.

Domínio portátil `{"type":"boolean"}`

## navigation.turn_indicator · Indicação visual de curva no GPS

Indicação visual de curva no GPS. Solicita a disponibilidade desta função, sem determinar sua intensidade.

Domínio portátil `{"type":"boolean"}`

## text.closed_captions · Legendas de sons não verbais

Representação textual de sons não verbais relevantes à partida.

Domínio portátil `{"type":"boolean"}`

## text.direction · Direção de origem da fala

Indica visualmente a direção de onde vem a fala, inclusive quando o falante estiver fora do enquadramento.

Domínio portátil `{"type":"boolean"}`

## text.language · Seleção de idioma do texto

Permite escolher o idioma do texto da interface. O idioma de diálogos legendados tem seleção própria quando documentada.

Domínio portátil `{"type":"boolean"}`

## text.localized_overlay · Sobreposição de texto localizado

Sobreposição de texto localizado. Solicita a disponibilidade desta função, sem determinar sua intensidade.

Domínio portátil `{"type":"boolean"}`

## text.sign_language · Interpretação em língua de sinais

Disponibiliza interpretação em uma língua de sinais. A língua, os trechos e os modos cobertos precisam de confirmação.

Domínio portátil `{"type":"boolean"}`

## text.speaker_colors · Cores por falante

Cor associada ao falante. Não substitui a identificação por texto.

Domínio portátil `{"type":"boolean"}`

## text.speaker_names · Identificação de falantes

Identificação textual do falante quando a identidade é conhecida.

Domínio portátil `{"type":"boolean"}`

## text.subtitle_background · Fundo das legendas

Ativação do fundo atrás do texto. Intensidade é uma preferência separada.

Domínio portátil `{"type":"boolean"}`

## text.subtitle_language · Idioma das legendas

Idioma de exibição das falas, independente do idioma do áudio e dos menus.

Domínio portátil `{"type":"enum","options":["pt-BR","en","fr","it","de","es-ES","es-419","pl","ru","ja","ko"]}`

## text.subtitle_opacity · Opacidade do fundo das legendas

Opacidade do fundo das legendas de 0 (transparente) a 1 (opaco).

Domínio portátil `{"type":"float","min":0,"max":1,"unit":"ratio"}`

## text.subtitle_size · Tamanho das legendas

Tamanho das legendas. Classe ordinal de tamanho. Não implica uma altura física ou equivalência em pixels.

Domínio portátil `{"type":"enum","options":["small","medium","large","x_large","xx_large","xxx_large"]}`

## text.subtitles · Legendas de diálogo

Exibição do diálogo falado como texto. Não implica representação de efeitos sonoros.

Domínio portátil `{"type":"boolean"}`

## text.ui_size · Tamanho do texto da interface

Tamanho do texto da interface. Classe ordinal de tamanho. Não implica uma altura física ou equivalência em pixels.

Domínio portátil `{"type":"enum","options":["small","medium","large","x_large","xx_large","xxx_large"]}`

## video.alert_effects · Intensidade dos efeitos de alerta

Intensidade dos efeitos de alerta. Fração da intensidade entre ausência (0) e máximo (1) na escala declarada.

Domínio portátil `{"type":"float","min":0,"max":1,"unit":"ratio"}`

## video.brightness · Ajuste da luminosidade

Ajuste da luminosidade. Fração da intensidade entre ausência (0) e máximo (1) na escala declarada.

Domínio portátil `{"type":"float","min":0,"max":1,"unit":"ratio"}`

## video.color_ui · Intensidade da compensação de cores na interface

Intensidade da compensação de cores na interface. Fração da intensidade entre ausência (0) e máximo (1) na escala declarada.

Domínio portátil `{"type":"float","min":0,"max":1,"unit":"ratio"}`

## video.color_world · Intensidade da compensação de cores no cenário

Intensidade da compensação de cores no cenário. Fração da intensidade entre ausência (0) e máximo (1) na escala declarada.

Domínio portátil `{"type":"float","min":0,"max":1,"unit":"ratio"}`

## video.colorblind · Paletas para daltonismo

Oferece alternativas de cor para distinguir informação visual. Registrar se afeta interface, mundo ou ambos.

Domínio portátil `{"type":"boolean"}`

## video.damage_effects · Intensidade de efeitos ao receber dano

Intensidade de efeitos ao receber dano. Fração da intensidade entre ausência (0) e máximo (1) na escala declarada.

Domínio portátil `{"type":"float","min":0,"max":1,"unit":"ratio"}`

## video.dark_flash · Substituição de clarão por escurecimento

Substituição de clarão por escurecimento. Solicita a disponibilidade desta função, sem determinar sua intensidade.

Domínio portátil `{"type":"boolean"}`

## video.depth_of_field · Controle de profundidade de campo

Controle de profundidade de campo. Solicita a disponibilidade desta função, sem determinar sua intensidade.

Domínio portátil `{"type":"boolean"}`

## video.film_grain · Controle de granulação

Controle de granulação. Fração da intensidade entre ausência (0) e máximo (1) na escala declarada.

Domínio portátil `{"type":"float","min":0,"max":1,"unit":"ratio"}`

## video.flash_reduction · Redução geral de flashes

Reduz a frequência ou a intensidade de flashes. O controle isolado não demonstra a eliminação de todos os efeitos.

Domínio portátil `{"type":"boolean"}`

## video.high_contrast · Destaque de elementos com alto contraste

Separa elementos relevantes do fundo por contraste elevado. Identificar se a função cobre cenários, personagens ou interface.

Domínio portátil `{"type":"boolean"}`

## video.lens_distortion · Controle da distorção de lente

Controle da distorção de lente. Solicita a disponibilidade desta função, sem determinar sua intensidade.

Domínio portátil `{"type":"boolean"}`

## video.motion_blur · Intensidade do desfoque de movimento

Intensidade do desfoque de movimento. Fração da intensidade entre ausência (0) e máximo (1) na escala declarada.

Domínio portátil `{"type":"float","min":0,"max":1,"unit":"ratio"}`

## video.vignette · Controle de escurecimento das bordas

Controle de escurecimento das bordas. Fração da intensidade entre ausência (0) e máximo (1) na escala declarada.

Domínio portátil `{"type":"float","min":0,"max":1,"unit":"ratio"}`

## wheel.axis_inversion · Inversão de eixos do volante ou pedais

Inversão de eixos do volante ou pedais. Solicita a disponibilidade desta função, sem determinar sua intensidade.

Domínio portátil `{"type":"boolean"}`

## wheel.centering · Força de centralização do volante

Força de centralização do volante. Fração da intensidade entre ausência (0) e máximo (1) na escala declarada.

Domínio portátil `{"type":"float","min":0,"max":1,"unit":"ratio"}`

## wheel.damping · Amortecimento do volante

Amortecimento do volante. Fração da intensidade entre ausência (0) e máximo (1) na escala declarada.

Domínio portátil `{"type":"float","min":0,"max":1,"unit":"ratio"}`

## wheel.force_feedback · Intensidade do retorno de força

Intensidade do retorno de força. Fração da intensidade entre ausência (0) e máximo (1) na escala declarada.

Domínio portátil `{"type":"float","min":0,"max":1,"unit":"ratio"}`

## wheel.linearity · Linearidade da direção

Linearidade da direção. Solicita a disponibilidade desta função, sem determinar sua intensidade.

Domínio portátil `{"type":"boolean"}`

## wheel.sensitivity · Sensibilidade da direção

Sensibilidade da direção. Solicita a disponibilidade desta função, sem determinar sua intensidade.

Domínio portátil `{"type":"boolean"}`
