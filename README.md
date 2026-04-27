# geoshot

### Filtra e ordena fotos JPEG por localização geográfica usando dados EXIF.

#### Ideal para criar timelines de viagens ou analisar fotos por região.

## Descrição

Feito puramente em C, esse programa lê um diretório de imagens,
extrai dados de data e geolocalização (latitude e longitude), 
filtra as fotos que foram tiradas dentro do quadrante e
imprime uma lista ordenada por data (mais antiga para mais recente)
com as informações das fotos filtradas.

## Quick start

```bash
sudo apt install build-essential libexif-dev

git clone https://github.com/canhete/geoshot
cd geoshot/

make
sudo make install

geoshot --create --dir ./fotos \
  --lat-min 23,30,0,S --lon-min 24,0,0,W \
  --lat-max 46,0,0,S --lon-max 47,0,0,W
```

## Compilação e instalação

Clone o repositório ou baixe o código-fonte:

```bash
git clone https://github.com/canhete/geoshot
```

Acesse a pasta do programa.

```bash
cd geoshot/
```

Crie um executável com `make` e instale o programa.

Por padrão o binário será instalado em `/usr/local/bin`.

```bash
make
sudo make install # Instala em /usr/local/bin
```

## Desinstalação

Acesse a pasta do programa
```bash
cd <repo>
```

Execute o makefile para desinstalar

```bash
sudo make uninstall # Desinstala o programa
```

## Dependências

Esse programa requer biblioteca `libexif` e ferramentas do pacote `build-essential` para compilação.

```bash
# Arch / Manjaro
sudo pacman -S base-devel libexif
```

```bash
# Debian / Ubuntu / Linux Mint
sudo apt install build-essential libexif-dev
```

```bash
# Fedora
sudo dnf install @development-tools libexif-devel
```

```bash
# OpenSUSE
sudo zypper install libexif-devel
```

```bash
# Alpine Linux
sudo apk add build-base libexif-dev
```

## Uso

### Ajuda

Para obter informações detalhadas dos argumentos e modos utilize a flag `--help`.

Sintaxe:

```bash
geoshot --help
```

### Criar timeline

Para criar uma timeline de fotos, use o argumento `--create`
forneça o diretório onde estão as imagens com `--dir` e os 
pontos de coordenadas geográficas que formarão o quadrante 
de filtro. As coordenadas em GMS são convertidas internamente 
para o formato decimal.

Formato das coordenadas: (graus, minutos, segundos, referencial)

`--lat-min`: para latitude mínima.

Exemplo: ```23,30,0,S```

`--lon-min`: para longitude mínima.

Exemplo: ```24,10,5,W```

`--lat-max`: para latitude máxima.

Exemplo: ```5,20,0,N```

`--lon-max`: para longitude máxima.

Exemplo: ```47,16,0,E```

Opcionalmente, há a opção de fornecer 
um arquivo de saída `.csv` com `--output` para os dados obtidos.

Sintaxe:
```bash
geoshot --create --dir <diretorio> \
        --lat-min <graus,min,segs,ref> --lon-min <graus,min,segs,ref> \
        --lat-max <graus,min,segs,ref> --lon-max <graus,min,segs,ref> \
        --output [<arquivo>]
```

Exemplo:
```bash
geoshot --create --dir ./fotos \
        --lat-min 23,30,0,S --lon-min 24,10,5,W \
        --lat-max 5,20,0,N  --lon-max 47,16,0,WE \
        --output resultado.csv
```

### Formato de saída CSV

O programa é capaz de gravar os dados das fotos filtradas em arquivo `.csv`.
Esse arquivo segue a seguinte estrutura de dados:

Formato:

```csv
posicao;nome;data;latitude;longitude
<pos>;<nome_arquivo>;<data>;<lat_decimal>;<lon_decimal>
```

Exemplo:

```csv
posicao;nome;data;latitude;longitude
1;germany-garching-heide.jpg;2018:08:29 19:31:19;48.004275;11.009361
2;italy-garda-lake-sailing-club.jpg;2018:09:16 11:08:41;45.019631;10.015661
3;germany-allgaeu-fliegenpilz.jpg;2018:09:30 13:43:42;47.004906;10.005750
4;germany-english-garden.jpg;2018:11:27 16:27:42;48.013728;11.010189.009361
```

### Imprimir CSV

Opcionalmente, há a opção de imprimir um CSV gravado ao invés
de criar a timeline novamente para exibir a lista. Forneça o
arquivo `.csv` com o argumento `--print`.

Sintaxe:
```bash
geoshot --print <arquivo>
```

Exemplo:
```bash
geoshot --print resultado.csv
```
