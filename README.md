# Projeto BCM – Body Control Module com ESP32 e Rede CAN

## 1. Sobre o projeto

Este repositório apresenta o desenvolvimento de um **Body Control Module (BCM)**, módulo eletrônico responsável pelo gerenciamento de funções de carroceria e conforto de um veículo.

O projeto utiliza microcontroladores ESP32, comunicação pela rede CAN e um aplicativo Android desenvolvido para funcionar como painel de visualização e interação com o sistema.

O objetivo é aplicar conceitos de sistemas embarcados, comunicação automotiva e integração entre hardware e software.

## 2. Objetivos

- Desenvolver um sistema embarcado para simular funções de um módulo BCM.
- Implementar a comunicação entre unidades eletrônicas por meio da rede CAN.
- Definir mensagens e sinais utilizando arquivos DBC.
- Utilizar o CANoe para apoiar a simulação e análise das mensagens CAN.
- Desenvolver um aplicativo Android para visualizar informações e interagir com o sistema.
- Integrar hardware e software em uma arquitetura de controle veicular.

## 3. Arquitetura do sistema

O projeto está organizado em três partes principais.

### 3.1. Unidades eletrônicas – ESP32

Os microcontroladores ESP32 executam o firmware responsável pelo controle das funções do BCM, leitura de entradas, acionamento de saídas e comunicação com os demais componentes.

A comunicação entre as unidades eletrônicas utiliza a rede CAN, com auxílio de transceptores CAN.

### 3.2. Comunicação CAN e CANoe

A rede CAN permite a troca de informações entre as unidades eletrônicas.

Os arquivos DBC descrevem as mensagens, identificadores e sinais utilizados na comunicação. O Vector CANoe é utilizado como ferramenta de apoio para simulação, transmissão e análise dessas mensagens.

### 3.3. Aplicativo Android

O aplicativo funciona como um painel de visualização do sistema, apresentando informações do veículo e permitindo a interação com as funções implementadas no BCM.

A comunicação entre o aplicativo e a unidade eletrônica utiliza conexão Bluetooth.

## 4. Funcionalidades do BCM

O sistema contempla funções de carroceria e conforto, incluindo:

- **Iluminação:** controle dos estados de iluminação do veículo.
- **Setas direcionais:** acionamento dos indicadores de direção esquerdo e direito.
- **Pisca-alerta:** acionamento simultâneo dos indicadores de direção.
- **Travas elétricas:** simulação dos comandos de travamento e destravamento das portas.
- **Iluminação interna:** controle da intensidade luminosa.
- **Sensor de luminosidade:** leitura da luminosidade ambiente.
- **Limpadores de para-brisa:** controle da velocidade de funcionamento.
- **Sinalização sonora:** utilização de buzzer para representar alertas e acionamentos.

As funcionalidades são integradas ao firmware das unidades eletrônicas e aos recursos de visualização do aplicativo.

## 5. Tecnologias e ferramentas utilizadas

| Tecnologia / ferramenta | Aplicação |
|---|---|
| ESP32 | Processamento e controle embarcado |
| C | Desenvolvimento do firmware |
| ESP-IDF | Ambiente de desenvolvimento do ESP32 |
| CAN | Comunicação entre unidades eletrônicas |
| TJA1050 | Transceptor da interface CAN |
| DBC | Descrição das mensagens e sinais CAN |
| Vector CANoe | Simulação e análise da comunicação CAN |
| Android | Plataforma do aplicativo |
| Kotlin | Desenvolvimento do aplicativo Android |
| XML | Construção das interfaces Android |
| Android Studio | Desenvolvimento e compilação do aplicativo |

## 6. Estrutura do repositório

```text
Projeto-BCM_RedeCAN/
│
├── BCM_Android/
│   └── BCM_TopicosAvan/
│       ├── app/
│       │   └── src/
│       │       └── main/
│       │           ├── java/
│       │           └── res/
│       ├── gradle/
│       ├── build.gradle.kts
│       └── settings.gradle.kts
│
├── BCM_ESP32/
│   └── bcm_esp32/
│       ├── CANoe/
│       │   ├── BCM_R8_SIMPLES.dbc
│       │   └── BCM_R8_SIMULACAO_BYTE0.dbc
│       ├── main/
│       ├── tests/
│       ├── CMakeLists.txt
│       └── sdkconfig.defaults
│
├── BCM_TA.apk
├── .gitignore
└── README.md
```

### Descrição das pastas

- **BCM_Android:** código-fonte do aplicativo Android, interfaces e configurações de compilação.
- **BCM_ESP32:** firmware desenvolvido para o ESP32, arquivos de configuração e testes.
- **CANoe:** arquivos DBC utilizados na descrição das mensagens da rede CAN.
- **BCM_TA.apk:** pacote de instalação do aplicativo Android compilado.

## 7. Como executar os projetos

### 7.1. Firmware ESP32

**Requisitos:**
- ESP-IDF instalado e configurado.
- Visual Studio Code com extensão ESP-IDF ou terminal configurado.
- Placa ESP32 e componentes de hardware necessários.

**Procedimento:**

1. Acesse a pasta `BCM_ESP32/bcm_esp32`.
2. Abra o projeto no ambiente configurado com ESP-IDF.
3. Confira as configurações de acordo com a placa utilizada.
4. Compile o firmware.
5. Grave o programa no ESP32 e utilize o monitor serial para acompanhar a execução.

Os arquivos `LEIA_ME_R8.md` e `LEIA_ME_MODO_COMPLETO.txt`, presentes na pasta do firmware, contêm informações complementares sobre as versões do projeto.

### 7.2. Aplicativo Android

**Requisitos:**
- Android Studio.
- Android SDK e ferramentas de compilação do Gradle.

**Procedimento:**

1. Acesse a pasta `BCM_Android/BCM_TopicosAvan`.
2. Abra o projeto pelo Android Studio.
3. Aguarde a sincronização do Gradle.
4. Execute o aplicativo em um dispositivo Android compatível ou gere um APK pelo Android Studio.

### 7.3. Instalação do APK

Para instalar diretamente o aplicativo, acesse:

[BCM_TA.apk – Download do aplicativo](BCM_TA.apk)

A instalação deve ser realizada em um dispositivo Android compatível. Pode ser necessário autorizar a instalação de aplicativos provenientes de fontes externas.

## 8. Estado atual do desenvolvimento

O projeto encontra-se em desenvolvimento incremental.

Entre os resultados já alcançados estão:

- Desenvolvimento inicial do firmware das unidades eletrônicas.
- Implementação da comunicação entre as unidades eletrônicas por meio da rede CAN.
- Criação dos arquivos DBC para organização dos sinais e mensagens.
- Utilização do CANoe como ferramenta de apoio à comunicação e simulação.
- Desenvolvimento da interface do aplicativo Android.
- Integração e comunicação entre a unidade eletrônica e o aplicativo para visualização e interação com o sistema.

Novas funcionalidades, testes e melhorias poderão ser incorporados conforme a evolução do projeto.

## 9. Considerações finais

O desenvolvimento do BCM proporciona a aplicação prática de conceitos de sistemas embarcados, redes automotivas e integração entre hardware e software.

A utilização do ESP32, da rede CAN, do CANoe e de um aplicativo Android permite explorar a comunicação entre diferentes módulos e a simulação de funções presentes em sistemas automotivos.

Este repositório reúne os códigos-fonte, arquivos de comunicação e o aplicativo desenvolvidos durante o projeto acadêmico.

---

**Projeto acadêmico – Body Control Module (BCM)**

**Repositório:** [Projeto-BCM_RedeCAN](https://github.com/WillsGuerra/Projeto-BCM_RedeCAN)
