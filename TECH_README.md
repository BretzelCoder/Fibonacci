# README technique — Fibonacci

Documentation d'installation, de configuration et d'exécution du dépôt.
Pour la description fonctionnelle et algorithmique de la partie Python, voir [README.md](README.md).

Le dépôt contient **cinq stacks indépendantes** qui traitent le même sujet (comparaison de stratégies de cache sur le calcul de F(n)) :

| Stack | Emplacement | Rôle |
|-------|-------------|------|
| Python | racine du dépôt | CLI + interface Flet, 4 implémentations, suite pytest |
| .NET 9 + Vue 3 | [fibonacci-dotnet/](fibonacci-dotnet/) | API REST + SPA de visualisation |
| Java 21 + Spring Boot 3 | [fibonacci-java/](fibonacci-java/) | API REST + interface rendue serveur (Thymeleaf) |
| C++20 natif | [fibonacci-cpp/](fibonacci-cpp/) | CLI native + bibliothèque, suite GoogleTest |
| Rust natif | [fibonacci-rust/](fibonacci-rust/) | CLI native + bibliothèque, tests intégrés `cargo test` |

Le dossier [openspec/](openspec/) contient les specs et propositions de changement (pipeline *spec-driven development*) ; il ne fait pas partie du code exécutable.

---

## 1. Prérequis

### Communs
- **Git**
- Windows / macOS / Linux (les commandes ci-dessous sont données pour **PowerShell** ; les équivalents bash sont indiqués quand la syntaxe diffère)

### Stack Python
| Outil | Version | Vérification |
|-------|---------|--------------|
| Python | 3.10+ (testé en 3.14.3) | `python --version` |
| pip | fourni avec Python | `pip --version` |

### Stack Java
| Outil | Version | Vérification |
|-------|---------|--------------|
| JDK | 21 (LTS, testé en 21.0.12.1 Microsoft) | `java -version` |
| Maven | non requis — le wrapper `mvnw` est versionné | `mvn -version` (facultatif) |

### Stack C++
| Outil | Version | Vérification |
|-------|---------|--------------|
| CMake | 3.28+ | `cmake --version` |
| Compilateur C++20 avec `std::format` | MSVC (VS 2022 recommandé), GCC 13+ ou Clang 17+ (testé en Clang 22.1.8) | `cl` / `g++ --version` / `clang++ --version` |

Détails et remarque sur le SDK Windows : [§6.2](#62-installation).

### Stack Rust
| Outil | Version | Vérification |
|-------|---------|--------------|
| Rust | stable 1.85+ (edition 2024, testé en 1.100.1) | `rustc --version` |
| Cargo | fourni avec rustup | `cargo --version` |

Installation : [rustup.rs](https://rustup.rs). La dépendance unique (`num-bigint`) est téléchargée automatiquement au premier `cargo build`, à la version exacte figée par le `Cargo.lock` versionné.

### Stack .NET / Vue
| Outil | Version | Vérification |
|-------|---------|--------------|
| SDK .NET | 9.0 (testé en 9.0.314) | `dotnet --version` |
| Node.js | ^20.19 ou >=22.12 — requis par Vite 8 (testé en 24.14.0) | `node --version` |
| npm | 10+ (testé en 11.9.0) | `npm --version` |

Téléchargements : [SDK .NET 9](https://dotnet.microsoft.com/download/dotnet/9.0) · [Node.js LTS](https://nodejs.org/)

---

## 2. Récupération du dépôt

```powershell
git clone <url-du-depot> Fibonacci
cd Fibonacci
```

---

## 3. Stack Python

### 3.1 Installation

```powershell
python -m venv .venv
.\.venv\Scripts\Activate.ps1      # bash/macOS/Linux : source .venv/bin/activate
pip install -r requirements.txt
```

Dépendances (`requirements.txt`) :
- `sympy>=1.12` — implémentation *fast doubling* de référence
- `flet>=0.24.0` — interface graphique (inutile si vous n'utilisez que la CLI)
- `pytest>=8.0` et `pytest-cov>=5.0` — suite de tests

> Si la PowerShell refuse d'exécuter `Activate.ps1`, autoriser les scripts locaux pour la session :
> `Set-ExecutionPolicy -Scope Process -ExecutionPolicy RemoteSigned`

### 3.2 Utilisation

```powershell
python MyFibonacciTest.py     # CLI : saisie de n, comparatif des 4 implémentations
python fibonacci_flet.py      # interface graphique Flet
```

Bornes appliquées : `n ≤ 35` pour la récursion naïve, `n ≤ 5000` pour les autres.

L'interface Flet persiste l'historique des calculs dans `fibonacci_history.json` à la racine du dépôt (fichier gitignoré, créé au premier lancement).

### 3.3 Tests

```powershell
pytest                    # configuration dans pytest.ini : testpaths = tests
pytest --cov              # avec couverture (pytest-cov)
```

La suite couvre `fibonacci_algorithms.py` (exactitude, concordance entre implémentations, entrées invalides, comportement du cache) et `fibonacci_service.py` (orchestration, cas ignorés, sélection du meilleur résultat).

### 3.4 Organisation des modules

| Fichier | Responsabilité |
|---------|----------------|
| [fibonacci_algorithms.py](fibonacci_algorithms.py) | fonctions pures + `measure_execution` |
| [fibonacci_service.py](fibonacci_service.py) | couche service (modèles, orchestration) |
| [fibonacci_history.py](fibonacci_history.py) | persistance JSON de l'historique des calculs de la GUI |
| [fibonacci_flet.py](fibonacci_flet.py) | vue Flet |
| [MyFibonacciTest.py](MyFibonacciTest.py) | point d'entrée CLI |
| [tests/](tests/) | suite pytest |

---

## 4. Stack .NET 9 + Vue 3

### 4.1 Structure

```
fibonacci-dotnet/
├── Fibonacci.sln
├── src/Fibonacci.Api/            # API ASP.NET Core 9 (controllers)
│   ├── Algorithms/               # 4 implémentations derrière IFibonacciAlgorithm
│   ├── Constants/                # bornes MaxN (5000) et MaxNNaive (35)
│   ├── Controllers/              # FibonacciController
│   ├── Infrastructure/           # BigIntegerJsonConverter (sérialisation BigInteger)
│   ├── Models/                   # records de requête/réponse
│   ├── Services/                 # FibonacciService (orchestration + mesure)
│   └── Program.cs                # DI, CORS, OpenAPI/Scalar, gestion d'erreurs
├── tests/Fibonacci.Tests/        # xUnit + FluentAssertions (53 tests)
└── frontend/                     # Vue 3 + TypeScript + Vite + Tailwind
    └── src/{components,composables,services,types}
```

### 4.2 Installation

```powershell
cd fibonacci-dotnet
dotnet restore Fibonacci.sln
cd frontend
npm install
cd ..
```

### 4.3 Exécution

L'application nécessite **deux processus** : l'API et le serveur de développement Vite.

**Terminal 1 — API** (depuis `fibonacci-dotnet/`) :

```powershell
$env:ASPNETCORE_ENVIRONMENT = "Development"
dotnet run --project src/Fibonacci.Api --urls "http://localhost:5000"
```

```bash
# bash
ASPNETCORE_ENVIRONMENT=Development dotnet run --project src/Fibonacci.Api --urls "http://localhost:5000"
```

**Terminal 2 — frontend** (depuis `fibonacci-dotnet/frontend/`) :

```powershell
npm run dev
```

Puis ouvrir **http://localhost:5173**.

> **Le port 5000 n'est pas optionnel.** `launchSettings.json` est volontairement exclu du dépôt (voir [fibonacci-dotnet/.gitignore](fibonacci-dotnet/.gitignore)), donc aucun profil de lancement n'impose d'URL. Or deux éléments sont câblés sur `http://localhost:5000` :
> - le proxy `/api` du serveur Vite ([frontend/vite.config.ts](fibonacci-dotnet/frontend/vite.config.ts)) ;
> - la politique CORS `AllowVueDev`, qui autorise l'origine `http://localhost:5173` ([Program.cs](fibonacci-dotnet/src/Fibonacci.Api/Program.cs)).
>
> `ASPNETCORE_ENVIRONMENT=Development` est également requis pour exposer la documentation d'API (voir 4.4) : sans lui l'environnement est `Production` et les routes OpenAPI/Scalar renvoient 404.

### 4.4 Documentation d'API (environnement Development uniquement)

| Ressource | URL |
|-----------|-----|
| Scalar (UI interactive) | http://localhost:5000/scalar/v1 |
| Document OpenAPI (JSON) | http://localhost:5000/openapi/v1.json |

### 4.5 Endpoint

`POST /api/fibonacci/compute`

Requête :

```json
{ "n": 30, "includeNaive": true }
```

- `n` : entier dans `[0, 5000]` — hors bornes ⇒ `400` avec un `ValidationProblemDetails`
- `includeNaive` : `false` exclut la récursion naïve du comparatif (défaut `true`). Elle est de toute façon ignorée au-delà de `n = 35`, avec un `skipReason` explicite.

Réponse (extrait réel pour `n = 30`) :

```json
{
  "n": 30,
  "results": [
    {
      "name": "recursive", "label": "Naive Recursive",
      "timeComplexity": "O(2^n)", "spaceComplexity": "O(n)",
      "n": 30, "result": "832040", "timeSeconds": 0.0416894,
      "cacheStats": null, "skipped": false, "skipReason": null
    },
    {
      "name": "memoized", "label": "Memoized (IMemoryCache)",
      "timeComplexity": "O(n)", "spaceComplexity": "O(n)",
      "n": 30, "result": "832040", "timeSeconds": 0.001054,
      "cacheStats": { "hits": 28, "misses": 31, "total": 59, "hitRatio": 0.4745762711864407 },
      "skipped": false, "skipReason": null
    }
  ],
  "allMatch": true,
  "bestName": "Iterative",
  "bestTimeSeconds": 0.0001148
}
```

`result` est une **chaîne** : les valeurs sont des `BigInteger` sérialisés par [BigIntegerJsonConverter](fibonacci-dotnet/src/Fibonacci.Api/Infrastructure/BigIntegerJsonConverter.cs) pour éviter toute perte de précision côté JavaScript.

Test rapide sans frontend :

```powershell
curl -X POST http://localhost:5000/api/fibonacci/compute -H "Content-Type: application/json" -d '{\"n\":30,\"includeNaive\":true}'
```

### 4.6 Algorithmes exposés

| `name` | Label | Temps | Espace | Borne | Cache |
|--------|-------|-------|--------|-------|-------|
| `recursive` | Naive Recursive | O(2ⁿ) | O(n) | 35 | — |
| `memoized` | Memoized (IMemoryCache) | O(n) | O(n) | 5000 | `IMemoryCache`, hits/misses exposés |
| `iterative` | Iterative | O(n) | O(1) | 5000 | — |
| `fast-doubling` | Fast Doubling | O(log n) | O(log n) | 5000 | — |

Le cache mémoïsé est borné à 10 000 entrées (`SizeLimit`), avec expiration glissante de 10 minutes et invalidation O(1) par `CancellationChangeToken` — il est réinitialisé avant chaque mesure pour que les statistiques restent comparables d'un appel à l'autre.

L'ordre d'enregistrement dans le conteneur DI ([Program.cs](fibonacci-dotnet/src/Fibonacci.Api/Program.cs)) détermine l'ordre d'affichage des résultats.

### 4.7 Tests

```powershell
cd fibonacci-dotnet
dotnet test Fibonacci.sln
```

Résultat attendu : **53 tests, 0 échec** (xUnit + FluentAssertions).

### 4.8 Build de production

```powershell
# API
cd fibonacci-dotnet
dotnet publish src/Fibonacci.Api -c Release -o publish

# Frontend (type-check vue-tsc puis bundle Vite dans frontend/dist)
cd frontend
npm run build
```

Scripts npm disponibles : `dev`, `build`, `preview`, `type-check`.

> **TypeScript est volontairement maintenu en 5.x.** `vue-tsc` 3.x se greffe sur `typescript/lib/tsc`, que TypeScript 7 (compilateur natif) n'expose plus : `npm install -D typescript@latest` casse `npm run build` et `npm run type-check` avec `ERR_PACKAGE_PATH_NOT_EXPORTED`. Attendre une version de `vue-tsc` compatible avant de passer en 7.x.

> Le build de l'API utilise `TreatWarningsAsErrors` : tout avertissement du compilateur casse la build. C'est volontaire.

---

## 5. Stack Java 21 + Spring Boot 3

### 5.1 Structure

```
fibonacci-java/
├── pom.xml                       # Spring Boot 3.5, Java 21, -Werror
├── mvnw / mvnw.cmd / .mvn/       # Maven Wrapper (aucune installation de Maven requise)
├── src/main/java/com/bretzelcoder/fibonacci/
│   ├── algorithm/                # 4 implémentations derrière FibonacciAlgorithm
│   ├── config/                   # bornes, cache Caffeine, CORS
│   ├── model/                    # records de requête/réponse
│   ├── service/                  # orchestration + mesure
│   ├── web/                      # contrôleur API, contrôleur Thymeleaf, gestion d'erreurs
│   └── FibonacciApplication.java
├── src/main/resources/
│   ├── templates/index.html      # page Thymeleaf (formulaire + résultats)
│   ├── static/css/app.css
│   └── application.yml
└── src/test/java/                # JUnit 5 + AssertJ + MockMvc (54 tests)
```

### 5.2 Installation

Aucune. Le wrapper télécharge Maven au premier lancement ; seul un **JDK 21** est requis.

```powershell
cd fibonacci-java
.\mvnw verify        # bash/macOS/Linux : ./mvnw verify
```

### 5.3 Exécution

Un **seul processus**, contrairement à la stack .NET : l'interface est rendue par le serveur.

```powershell
cd fibonacci-java
.\mvnw spring-boot:run
```

Puis ouvrir **http://localhost:8080**.

> Le port **8080** est la valeur par défaut de Spring Boot et n'est pas configuré dans `application.yml`. C'est délibéré : l'API .NET est câblée sur 5000 et le serveur Vite sur 5173, donc les trois stacks peuvent tourner simultanément sans collision. Pour en changer ponctuellement : `.\mvnw spring-boot:run "-Dspring-boot.run.arguments=--server.port=9090"`.

L'interface fonctionne **sans JavaScript** : le formulaire est un POST HTML classique et la page ne charge aucun script.

### 5.4 Endpoint

`POST /api/fibonacci/compute` — **contrat identique à celui de l'API .NET** (mêmes noms de champs, même casing, `result` sérialisé en chaîne).

Requête :

```json
{ "n": 30, "includeNaive": true }
```

Réponse (extrait réel pour `n = 30`) :

```json
{
  "n": 30,
  "results": [
    {
      "name": "recursive", "label": "Naive Recursive",
      "timeComplexity": "O(2^n)", "spaceComplexity": "O(n)",
      "n": 30, "result": "832040", "timeSeconds": 0.0499091,
      "cacheStats": null, "skipped": false, "skipReason": null
    },
    {
      "name": "memoized", "label": "Memoized (Caffeine)",
      "timeComplexity": "O(n)", "spaceComplexity": "O(n)",
      "n": 30, "result": "832040", "timeSeconds": 0.0064921,
      "cacheStats": { "hits": 28, "misses": 31, "total": 59, "hitRatio": 0.4745762711864407 },
      "skipped": false, "skipReason": null
    }
  ],
  "allMatch": true,
  "bestName": "Iterative",
  "bestTimeSeconds": 2.59e-05
}
```

Les statistiques de cache (`hits: 28, misses: 31`) sont **exactement celles des stacks Python et .NET** pour `n = 30` — cette concordance est vérifiée par les tests des trois côtés.

Hors bornes ⇒ `400` avec un `ProblemDetail` (RFC 9457) qui porte en plus un champ `message`, afin que le gestionnaire d'erreurs du frontend Vue fonctionne sans modification.

Test rapide :

```powershell
curl -X POST http://localhost:8080/api/fibonacci/compute -H "Content-Type: application/json" -d '{\"n\":30,\"includeNaive\":true}'
```

### 5.5 Algorithmes exposés

| `name` | Label | Temps | Espace | Borne | Cache |
|--------|-------|-------|--------|-------|-------|
| `recursive` | Naive Recursive | O(2ⁿ) | O(n) | 35 | — |
| `memoized` | Memoized (Caffeine) | O(n) | O(n) | 5000 | Caffeine, hits/misses exposés |
| `iterative` | Iterative | O(n) | O(1) | 5000 | — |
| `fast-doubling` | Fast Doubling | O(log n) | O(log n) | 5000 | — |

L'ordre d'affichage vient des annotations `@Order` portées par chaque implémentation : Spring peuple le `List<FibonacciAlgorithm>` injecté dans le service en les triant, comme la DI .NET peuple `IEnumerable<IFibonacciAlgorithm>` par ordre d'enregistrement. Un test `@SpringBootTest` verrouille cette séquence.

Le cache est borné à 10 000 entrées avec expiration de 10 minutes après le dernier accès, et il est vidé avant chaque mesure pour que les statistiques restent comparables d'un appel à l'autre.

> **Pourquoi pas `@Cacheable` ?** L'abstraction cache de Spring repose sur des proxies AOP, qui n'interceptent que les appels venant de l'**extérieur** du bean. L'appel récursif de `memoized(n)` vers `memoized(n-1)` est un appel `this` : il ne traverse jamais le proxy et ne consulte donc jamais le cache. Annoter la méthode `@Cacheable` ne mettrait en cache que l'appel le plus externe et laisserait l'algorithme en O(2ⁿ) — indiscernable de la récursion naïve, mais bien plus déroutant. Le code passe donc directement par l'API Caffeine, ce que fait aussi la version .NET avec `IMemoryCache`.

> **Pourquoi un thread dédié ?** À `n = 5000`, la première passe du mémoïsé descend 5000 niveaux de récursion. Les threads de travail Tomcat n'ont pas la pile pour ça. La récursion tourne donc sur un thread créé avec une pile de 32 Mo, construit une seule fois au démarrage pour que sa création ne soit pas comptée dans la mesure. C'est l'équivalent JVM du `sys.setrecursionlimit` de la stack Python.

### 5.6 Tests

```powershell
cd fibonacci-java
.\mvnw test
```

Résultat attendu : **54 tests, 0 échec** (JUnit 5 + AssertJ + MockMvc).

La suite couvre les algorithmes (exactitude, concordance, entrées invalides, métadonnées déclarées), le comportement du cache (compteurs hits/misses, sémantique du reset, absence de `StackOverflowError` à `n = 5000`), l'orchestration du service, le **contrat JSON champ par champ**, la page Thymeleaf rendue pour de vrai, et le câblage Spring.

> Le test de contrat compare la liste exacte des champs sérialisés à celle déclarée dans [fibonacci-dotnet/frontend/src/types/fibonacci.ts](fibonacci-dotnet/frontend/src/types/fibonacci.ts). Il a déjà servi : Jackson ne sérialise que les *composants* d'un record, pas ses accesseurs dérivés, donc `total` et `hitRatio` manquaient au payload jusqu'à ce qu'ils soient annotés `@JsonProperty`.

### 5.7 Réutiliser le frontend Vue avec l'API Java

Le contrat étant identique, le SPA de la stack .NET fonctionne tel quel contre l'API Java. Il suffit de changer la cible du proxy dans [fibonacci-dotnet/frontend/vite.config.ts](fibonacci-dotnet/frontend/vite.config.ts) de `http://localhost:5000` vers `http://localhost:8080`. Aucune modification du code TypeScript n'est nécessaire : la politique CORS de la stack Java autorise déjà l'origine `http://localhost:5173`.

### 5.8 Build de production

```powershell
cd fibonacci-java
.\mvnw clean package          # produit target/fibonacci-1.0.0.jar (exécutable)
java -jar target/fibonacci-1.0.0.jar
```

> Le build utilise `-Xlint:all -Werror` : tout avertissement du compilateur casse la build, comme le `TreatWarningsAsErrors` de la stack .NET. C'est volontaire.

### 5.9 Note sur les mesures de temps

Les temps affichés sont des mesures **wall-clock uniques prises dans une JVM en cours d'exécution**. Le premier passage d'un algorithme paie la compilation JIT et peut être un ordre de grandeur plus lent que son régime établi — c'est pourquoi `bestName` peut différer de la réponse donnée par les stacks Python ou .NET pour le même `n`, et pourquoi le mémoïsé paraît anormalement lent au premier appel après le démarrage.

Le classement est donc **indicatif, pas un benchmark**. Une mesure rigoureuse sur JVM demande [JMH](https://github.com/openjdk/jmh) (warm-up, itérations multiples, protection contre l'élimination de code mort), ce qui sortirait du modèle requête/réponse partagé par les trois stacks et les rendrait incomparables. La page le rappelle sous le tableau de résultats.

---

## 6. Stack C++20 natif

Variante **native, sans runtime ni serveur** : une bibliothèque, une CLI et une suite GoogleTest. Elle reproduit le comportement de `MyFibonacciTest.py` (même déroulé, mêmes messages d'erreur, mêmes bornes `MAX_N = 5000` / `MAX_N_NAIVE = 35`) et les mêmes quatre algorithmes que les stacks Java et .NET.

### 6.1 Structure

```
fibonacci-cpp/
├── CMakeLists.txt                # C++20, -Wall -Wextra -Wpedantic -Wconversion -Werror (/W4 /WX sous MSVC)
├── include/fibonacci/            # API publique (en-têtes)
│   ├── algorithm.hpp             # Algorithm + CacheAwareAlgorithm (interfaces)
│   ├── fibonacci_cache.hpp       # table de mémoïsation + compteurs hits/misses
│   ├── *_algorithm.hpp           # 4 implémentations
│   ├── fibonacci_service.hpp     # orchestration + mesure (horloge injectable)
│   ├── report.hpp / cli.hpp      # affichage et boucle de la CLI
│   └── models.hpp, constants.hpp, big_int.hpp, cache_stats.hpp
├── src/                          # implémentations + main.cpp
└── tests/                        # GoogleTest (99 tests)
```

La logique vit dans la bibliothèque `fibonacci_core` ; `main.cpp` ne fait que l'assembler. `cli::run` et `print_report` prennent des flux en paramètre, ce qui les rend testables sans lancer de processus.

### 6.2 Installation

Il faut un compilateur C++20 avec `std::format`, et **CMake ≥ 3.28**. Boost.Multiprecision et GoogleTest sont téléchargés automatiquement à la première configuration (versions et empreintes SHA-256 figées dans les `CMakeLists.txt`). Le dépôt Boost fait environ 150 Mo ; il n'est téléchargé qu'une fois par dossier `build/`.

| Outil | Version | Remarque |
|-------|---------|----------|
| CMake | 3.28+ | `cmake --version` |
| MSVC | Visual Studio 2022 / Build Tools | charge de travail **« Développement Desktop en C++ »**, qui inclut le **SDK Windows** (voir §8) |
| GCC / Clang | 13+ / 17+ | pour `std::format` |

Testé en **Clang 22.1.8** (zig 0.17.1, Windows x64, Debug et Release). Le chemin **MSVC a été validé** avec MSVC 19.52 (Build Tools 18, SDK 10.0.26100, Debug et Release, 99/99 tests) après correction d'un test à référence pendante (voir §6.7).

#### Ouvrir un terminal configuré (MSVC)

Quand CMake est installé avec les Build Tools, il n'est pas dans le `PATH` d'un terminal ordinaire (PowerShell, cmd, VS Code) : `cl`, `rc` et les bibliothèques du SDK non plus. Trois options :

1. **Invite dédiée** : lancer « x64 Native Tools Command Prompt for VS » depuis le menu Démarrer — tout y est préchargé, les commandes du §6.3 fonctionnent directement.
2. **Depuis un terminal ordinaire** : charger l'environnement dans la même commande :

   ```powershell
   cmd /c '"C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\VC\Auxiliary\Build\vcvars64.bat" && cmake -S . -B build && cmake --build build --config Release'
   ```

3. **VS Code** : ouvrir le projet depuis l'invite Native Tools (`code .`) — le terminal intégré hérite alors de l'environnement MSVC. Sinon, utiliser la commande de l'option 2 dans le terminal intégré.

À partir de là, `cmake --version` doit répondre ; sinon, voir le §8.

### 6.3 Exécution

Des raccourcis dans `fibonacci-cpp/` enchaînent tout, y compris le chargement de l'environnement MSVC quand il manque (option 2 du §6.2). Ils se positionnent dans leur propre dossier et se lancent donc depuis la racine du dépôt comme depuis `fibonacci-cpp/` :

```powershell
.\fibonacci-cpp\build.cmd        # cmake -S . -B build + cmake --build build --config Release
.\fibonacci-cpp\test.cmd         # ctest -C Release --output-on-failure (refuse si pas de build/)
.\fibonacci-cpp\run.cmd 30       # lance la CLI (invite interactive si n est omis)
```

Les arguments éventuels sont transmis à l'outil sous-jacent : `build.cmd --clean-first`, `test.cmd -R ServiceTest`, etc.

Équivalent sans script, à la main :

```powershell
cd fibonacci-cpp
cmake -S . -B build
cmake --build build --config Release
.\build\Release\fibonacci_cli.exe        # interactif : demande n (défaut : 30)
.\build\Release\fibonacci_cli.exe 5000   # non interactif
```

Avec un générateur mono-configuration (Ninja, Makefiles), ajouter `-DCMAKE_BUILD_TYPE=Release` à la première commande ; l'exécutable est alors directement dans `build/`. Pour comparer les algorithmes, utiliser **Release** : en Debug, les temps reflètent surtout l'absence d'optimisation.

La sortie a la même structure que celle de la CLI Python (résultat, temps, statistiques de cache, contrôle d'intégrité, comparaisons deux à deux, résumé). Les temps sont affichés à la nanoseconde, la résolution de `std::chrono::steady_clock`, car un `0.000003` à la précision Python écraserait les écarts.

### 6.4 Algorithmes

| `name` | Libellé | Temps | Espace | Limite |
|--------|---------|-------|--------|--------|
| `recursive` | Naive Recursive | O(2^n) | O(n) | n ≤ 35, sur demande |
| `memoized` | Memoized (hash-map cache) | O(n) | O(n) | n ≤ 5 000 |
| `iterative` | Iterative | O(n) | O(1) | n ≤ 5 000 |
| `fast-doubling` | Fast Doubling | O(log n) | O(1) | n ≤ 5 000 |

Points propres à C++ :

- **Grands entiers** : `boost::multiprecision::cpp_int` (`BigInt`), car F(93) est le dernier terme qui tient dans un `uint64_t` et F(5000) compte 1045 chiffres. La récursion naïve, bornée à n ≤ 35, calcule en `uint64_t` pour mesurer le coût de la récursion elle-même et non celui de l'arithmétique multiprécision.
- **Fast doubling** : parcourt les bits de n du plus fort au plus faible, sans récursion (les stacks Java et .NET récursent sur n/2). C'est l'équivalent de `sympy.fibonacci` côté Python.
- **Contrat commun** : `Algorithm::compute` (non virtuelle) rejette `n < 0` et `n > max_n()` avec `std::out_of_range`, puis délègue à `do_compute`. Les implémentations n'ont pas à répéter la garde.

### 6.5 Le cache

C'est le cœur pédagogique du dépôt. `FibonacciCache` est une `std::unordered_map<int, BigInt>` dont chaque `find` compte un *hit* ou un *miss* : la même comptabilité que `functools.lru_cache`. Un calcul à froid de F(30) donne donc **`Hits=28, Misses=31`** en Python comme en C++ (les tests le vérifient).

- Le service appelle `reset_cache()` avant chaque mesure : le temps mesuré est toujours celui d'un calcul à froid, et les compteurs ne décrivent que ce calcul.
- Hors service, le cache persiste d'un appel à l'autre : relancer `compute(30)` sur le même objet ne coûte qu'un hit supplémentaire (`Hits=29, Misses=31`).
- `memoized(n)` évalue **explicitement** `n-1` puis `n-2` dans deux instructions. En C++, les opérandes de `+` ne sont pas séquencés : écrire `memoized(n-1) + memoized(n-2)` laisserait le compilateur choisir l'ordre, donc la forme de la récursion.
- Le cache n'est pas thread-safe ; le service, mono-thread, n'en a pas besoin.

### 6.6 Profondeur de récursion

À froid, `memoized(5000)` descend sur 5 000 niveaux. Sous Windows, la pile par défaut (1 Mo) ne suffit pas en Debug. La cible CMake `fibonacci_deep_stack` demande donc **16 Mo** à l'éditeur de liens (`/STACK` sous MSVC, `--stack` sous MinGW) et se propage à tout exécutable qui lie `fibonacci_core`. Linux et macOS donnent 8 Mo au thread principal, ce qui suffit. C'est l'équivalent de `sys.setrecursionlimit` côté Python et du thread à pile de 32 Mo côté Java. La taille se règle avec `-DFIBONACCI_STACK_BYTES=<octets>`.

### 6.7 Tests

```powershell
cd fibonacci-cpp
ctest --test-dir build -C Release --output-on-failure
```

99 tests GoogleTest : valeurs de référence (calculées avec l'implémentation Python), accord des quatre algorithmes, bornes, comptage hits/misses, comportement du service (ordre des résultats, algorithmes ignorés, détection de désaccord, sélection du plus rapide avec une **horloge scriptée** pour des temps déterministes), formatage du rapport, analyse des entrées de la CLI.

Options CMake : `-DFIBONACCI_BUILD_TESTS=OFF` évite de télécharger GoogleTest ; `-DFIBONACCI_WARNINGS_AS_ERRORS=OFF` désactive `-Werror` / `/WX` (utile avec un compilateur plus récent que ceux testés).

> Comme pour les autres stacks, les avertissements cassent la build (`-Werror` / `/WX`). C'est volontaire.

---

## 7. Stack Rust natif

Variante **native, sans runtime ni serveur**, miroir de la stack C++ : une bibliothèque (`fibonacci_rust`), une CLI et une suite de tests intégrée à Cargo. Mêmes bornes (`MAX_N = 5000` / `MAX_N_NAIVE = 35`), mêmes quatre algorithmes, même déroulé de rapport que `MyFibonacciTest.py` et la CLI C++.

### 7.1 Structure

```
fibonacci-rust/
├── Cargo.toml                    # edition 2024, dépendance unique num-bigint
├── Cargo.lock                    # versions exactes figées (versionné)
├── src/
│   ├── lib.rs                    # #![deny(warnings)] + racine du crate
│   ├── constants.rs              # MAX_N, MAX_N_NAIVE, WORKER_STACK_BYTES
│   ├── error.rs                  # OutOfRange (« n must be between 0 and 5000, was 5001. »)
│   ├── models.rs                 # CacheStats, AlgorithmResult, ComputeResponse
│   ├── algorithm.rs              # trait Algorithm (compute = garde + délégation)
│   ├── cache.rs                  # FibonacciCache (HashMap + compteurs hits/misses)
│   ├── algorithms/               # 4 implémentations
│   ├── service.rs                # orchestration + mesure (horloge injectable)
│   ├── report.rs                 # rendu du rapport (flux injectables)
│   ├── cli.rs                    # prompt interactif / argument, parse i64
│   └── main.rs                   # assemblage uniquement
└── tests/
    └── agreement.rs              # concordance des 4 implémentations (0..=30)
```

Toute la logique vit dans la bibliothèque ; `main.rs` n'assemble rien d'autre que les flux std. `cli::run` et `print_report` prennent des `Write` en paramètre : les tests couvrent les vrais chemins de code sans lancer de processus.

### 7.2 Installation

Uniquement **rustup** (donc `rustc` + `cargo`). Pas d'étape supplémentaire :

```powershell
cd fibonacci-rust
cargo build --release
```

### 7.3 Exécution

```powershell
cd fibonacci-rust
cargo run --release -- 30        # non interactif
cargo run --release              # interactif : « Enter n (default: 30): »
.\target\release\fibonacci-rust.exe 5000    # binaire direct
```

Le rapport reprend la structure de la CLI Python et de la CLI C++ : résultat (abrévié au-delà de 40 chiffres en `20 premiers…20 derniers (N digits)`, comme la vue Java), temps à la nanoseconde, statistiques de cache, contrôle d'intégrité, comparaisons deux à deux, résumé. Les erreurs (`n < 0`, `n > 5000`, entrée non entière) sortent sur `stderr` avec le code 1, avec les mêmes messages que la stack C++.

### 7.4 Algorithmes

| `name` | Libellé | Temps | Espace | Limite |
|--------|---------|-------|--------|--------|
| `recursive` | Naive Recursive | O(2^n) | O(n) | n ≤ 35, sur demande |
| `memoized` | Memoized (hash-map cache) | O(n) | O(n) | n ≤ 5 000 |
| `iterative` | Iterative | O(n) | O(1) | n ≤ 5 000 |
| `fast-doubling` | Fast Doubling | O(log n) | O(1) | n ≤ 5 000 |

Points propres à Rust :

- **Grands entiers** : `num_bigint::BigUint` (dépendance unique du crate). F(93) est le dernier terme dans un `u64` ; F(5000) compte 1045 chiffres. La récursion naïve calcule en `u64` pur, comme en C++ : elle mesure le coût de la récursion elle-même.
- **Contrat commun** : `Algorithm::compute` (méthode fournie, non redéfinissable) valide `0 <= n <= max_n()` une seule fois puis délègue à `do_compute`. Les implémentations ne répètent pas la garde — même forme que le wrapper C++.
- **Récursion mémoïsée sans état partagé** : le cache est **possédé** par `MemoizedAlgorithm` et la récursion passe par `&mut self`. Ni `RefCell`/`Mutex` (mutabilité intérieure), ni `Rc`/`Arc` (comptage de références), ni `unsafe` : le borrow checker suffit.
- **Ordre de récursion garanti** : `self.memoized(n - 1) + self.memoized(n - 2)` est une expression unique **déterministe** — Rust évalue les opérandes de `+` de gauche à droite. C'est la différence avec le C++, où le même code a dû être éclaté en deux instructions car l'ordre d'évaluation des opérandes de `+` n'y est pas défini.
- **Fast doubling** : itératif, parcours des bits de `n` du plus fort au plus faible (identités de doubling), comme la stack C++.

### 7.5 Le cache

`FibonacciCache` est une `HashMap<i32, BigUint>` dont chaque `find` compte un *hit* ou un *miss* — la même comptabilité que `functools.lru_cache`, `IMemoryCache`, Caffeine et la table C++. Un calcul à froid de F(30) donne **`Hits=28, Misses=31`** sur les cinq stacks (les tests le vérifient de chaque côté).

- Le service appelle `reset_cache()` avant chaque mesure : temps mesuré = calcul à froid, compteurs = ce calcul seul.
- Hors service, le cache persiste : rejouer `compute(30)` sur le même objet coûte un hit de plus.
- Le cache n'est pas thread-safe ; le service est mono-thread par construction (le thread worker ne fait qu'exécuter la passe de mesures).

### 7.6 Profondeur de récursion

À froid, `memoized(5000)` descend sur 5 000 niveaux ; sous Windows, la pile de 1 Mo du thread principal ne suffit pas en Debug. Le service exécute donc les algorithmes sur un **thread dédié de 16 Mo** (`std::thread::Builder::stack_size`, constante `WORKER_STACK_BYTES` dans `constants.rs`, modifiable dans le code), le thread principal ne faisant que `join`. C'est l'équivalent Rust du `/STACK:16000000` côté C++ et du thread à pile de 32 Mo côté Java.

### 7.7 Tests

```powershell
cd fibonacci-rust
cargo test                 # debug
cargo test --release       # release (ce que fait la CI d'un clone propre)
```

67 tests : valeurs de référence (0, 1, 10, 55, F(93) exact, 209 chiffres à n=1000, 1045 à n=5000), accord des quatre algorithmes sur 0..=30, bornes et messages d'erreur, comptage hits/misses (28/31 à froid, warm, reset, isolation par instance), comportement du service (ordre d'exécution, algorithmes ignorés, concordance, sélection du plus rapide avec une **horloge scriptée**, récursion pleine profondeur sans débordement de pile), formatage du rapport, parsing et déroulé de la CLI.

Les avertissements cassent la build : `#![deny(warnings)]` aux deux racines de crate, l'équivalent Rust de `-Werror` / `/WX`. C'est volontaire, comme partout ailleurs dans le dépôt. Les versions de dépendances sont figées par le `Cargo.lock` versionné, l'homologue des empreintes FetchContent de la stack C++.

---

## 8. Dépannage

| Symptôme | Cause probable | Correctif |
|----------|----------------|-----------|
| Frontend : erreurs réseau / 404 sur `/api/fibonacci/compute` | API non démarrée, ou démarrée sur un autre port que 5000 | relancer avec `--urls "http://localhost:5000"` |
| `/scalar/v1` renvoie 404 | environnement `Production` | définir `ASPNETCORE_ENVIRONMENT=Development` |
| Erreur CORS dans la console du navigateur | frontend servi ailleurs que sur `http://localhost:5173` | libérer le port 5173, ou ajouter l'origine dans la politique `AllowVueDev` |
| `MSB1009 : Le fichier projet n'existe pas` | commande `dotnet` lancée depuis la racine du dépôt | se placer dans `fibonacci-dotnet/` avant `dotnet run/build/test` |
| Port 5000 déjà occupé | autre service (parfois un service système) | libérer le port, ou changer **conjointement** `--urls`, le proxy Vite et la politique CORS |
| Java : `release version 21 not supported` | JDK antérieur à 21 sur le PATH | installer un JDK 21 et pointer `JAVA_HOME` dessus |
| Java : port 8080 déjà occupé | autre application | `.\mvnw spring-boot:run "-Dspring-boot.run.arguments=--server.port=9090"` |
| Java : `mvnw` refusé sous PowerShell | script non exécutable / chemin | lancer `.\mvnw` depuis `fibonacci-java/`, pas `mvnw` seul |
| C++ : `rc` introuvable, `kernel32.lib` introuvable, ou `could not find any instance of Visual Studio` | SDK Windows absent (le dossier `Windows Kits\10` est vide) : les Build Tools sont installés sans la charge C++ complète | dans Visual Studio Installer, ajouter **« Développement Desktop en C++ »** (ou le composant *SDK Windows 10/11*), puis ouvrir un *Developer PowerShell* |
| C++ : `The CXX compiler identification is unknown` / `nmake` introuvable | aucun compilateur détecté, CMake retombe sur NMake | lancer depuis un *Developer PowerShell for VS*, ou préciser `-G Ninja` / `-G "Visual Studio 17 2022"` |
| C++ : la première configuration est longue | téléchargement de Boost (~150 Mo) | normal, une seule fois par dossier `build/` |
| Rust : `link.exe introuvable` / erreurs de liaison MSVC | toolchain MSVC sans environnement Visual Studio chargé | lancer depuis un *Developer PowerShell for VS*, ou installer les Build Tools avec la charge « Développement Desktop en C++ » (rustup cible `x86_64-pc-windows-msvc` par défaut) |
| Rust : `no compatible target` / toolchain absente | rustup non installé ou toolchain stable absente | `rustup default stable` puis vérifier `rustc --version` |
| `Activate.ps1` bloqué | politique d'exécution PowerShell | `Set-ExecutionPolicy -Scope Process -ExecutionPolicy RemoteSigned` |

---

## 9. Éléments non versionnés

`bin/`, `obj/`, `target/` (Java, Rust), `build/` (C++), `node_modules/`, `dist/`, `__pycache__/`, `.venv/`, `fibonacci_history.json` et `launchSettings.json` sont ignorés (voir [.gitignore](.gitignore), [fibonacci-dotnet/.gitignore](fibonacci-dotnet/.gitignore), [fibonacci-java/.gitignore](fibonacci-java/.gitignore), [fibonacci-cpp/.gitignore](fibonacci-cpp/.gitignore) et [fibonacci-rust/.gitignore](fibonacci-rust/.gitignore)). Une installation propre passe donc toujours par `pip install`, `dotnet restore`, `npm install`, `mvnw verify`, `cmake -S . -B build` et `cargo build`.
