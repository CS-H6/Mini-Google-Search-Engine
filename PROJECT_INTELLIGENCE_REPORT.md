# Project Intelligence Report

## 1. Executive Summary

**Project:** Mini Google Search Engine  
**Project root:** repository root (the folder containing this report)  
**Purpose:** A local, browser-based search application that searches a collection of `.txt` files under `Docs/`. A C++ program implements both the search engine and a small HTTP server; a plain HTML/CSS/JavaScript frontend sends requests to that server.

The checked-in implementation is a compact, single-process application rather than a distributed search service. It loads documents into memory at startup, builds indexes, ranks matching documents, and returns JSON. User accounts and search history are persisted as JSON files under `data/`.

The source advertises a large collection of classical, “quantum-inspired,” and post-quantum algorithms. The implemented search path materially uses an inverted index, TF-IDF, cosine similarity, BM25, score-combination routines, a document graph/PageRank signal, query caching, spelling correction, and a result cap. Several other structures are built or exposed for demonstration/analysis but do not participate in ordinary retrieval. The quantum and cryptographic labels describe classical simulations and custom toy functions, not quantum computing or established cryptographic implementations.

### Evidence and confidence

- Statements below are based on the source, markup, styles, setup notes, and filenames present in the project root and its `Docs/`, `data/`, `uploads/`, and `tesseract-ocr/` directories.
- No source files were changed. No executable was run, and no build or tests were run.
- The contents of `data/users.json` were deliberately not inspected or reproduced because the application stores account passwords there. The report documents the schema from the C++ code instead.
- No test files, dependency manifest, or build-system manifest were found in the project inventory.
- The setup guide appears to describe an earlier/different layout; it references Python and backend files that are absent from the inspected project root. Treat its commands as unverified.

## 2. Purpose, Users, and Main Features

### Problem and intended users

The application provides local full-text retrieval over a set of topic-oriented text files. It appears intended as a learning/demo project for data structures, information retrieval, browser interfaces, and algorithm visualizations. It is not evidenced as a crawler, general web search engine, or production identity service.

### Implemented user-facing features

| Feature | Implementation evidence | Status |
|---|---|---|
| Search local text documents | C++ inverted index and `/api/search`; results include snippets and ranking values | Implemented |
| Query suggestions | Trie prefix lookup returned by `/api/suggestions` | Implemented |
| Search history UI | Frontend history view and C++ JSON persistence for the current in-process user | Partially implemented: individual remove controls do not remove entries |
| Account registration/login/logout | In-memory current-user state and `data/users.json` | Implemented in a demo form; no secure session/authentication boundary |
| Spelling suggestion | Levenshtein-distance scan over the vocabulary for a one-token miss | Implemented |
| “Feeling Lucky” | Frontend issues search and presents the first result (see `script.js`) | Implemented as a UI shortcut |
| Search result detail and download | Frontend fetches the returned document path; displays and downloads its text | Implemented, subject to static-file handling and path-safety concerns |
| Sentence extraction | `/api/extract-sentences` reads a named file, splits on periods, and returns matching sentences | Implemented; input path is not constrained to `Docs/` |
| Concept map | `/api/concept-map` ranks co-occurring terms for query tokens | Implemented |
| Quantum analysis panel | `/api/quantum-analysis` produces simulation and index metrics | Implemented as a classical demonstration |
| OCR image search | Browser-side Tesseract.js recognizes English text from a selected image and submits up to 200 characters | Implemented if the external script loads |
| Voice search | Browser SpeechRecognition/WebKit SpeechRecognition API | Browser-dependent |
| Refresh index | `/api/refresh-index` triggers an in-memory rebuild | Endpoint exists; rebuild does not reset all derived structures/cache |

The HTML includes an image-results container, but no image-search-results implementation or image-search endpoint was identified. The image button performs OCR-to-text search, not reverse image search. “About,” “Store,” and footer links are visual placeholders (`href="#"`).

## 3. Technology Stack and Dependencies

| Technology / dependency | Version evidence | Purpose and use | Required/optional evidence |
|---|---|---|---|
| C++ | No compiler/runtime version is declared. Structured bindings and other syntax indicate a C++17-or-newer language mode. | Search engine, in-memory indexes, local persistence, HTTP server, socket handling, JSON text generation | Essential |
| C++ Standard Library | Compiler-provided; no version pinned | Containers, algorithms, async tasks, synchronization, complex arithmetic, file I/O, timing, and strings | Essential |
| Winsock (`winsock2.h`, `ws2tcpip.h`) | Windows SDK version not stated | Windows TCP server; links `ws2_32.lib` through a pragma | Essential on Windows |
| POSIX sockets and `dirent` | OS library; version not stated | Alternative socket and directory-enumeration code paths for non-Windows builds | Intended alternative; not tested |
| HTML5 | N/A | Search page structure and controls ([`index.html`](./index.html)) | Essential |
| CSS | No framework or version | Responsive layout and component styles ([`styles.css`](./styles.css)) | Essential |
| Browser JavaScript | No package manifest or language version | UI behavior and API calls ([`script.js`](./script.js)) | Essential |
| Tesseract.js | `4.0.3` in the CDN URL | In-browser English OCR for image-to-text search | Optional feature; requires network access to CDN |
| Google Fonts / Roboto | No immutable version specified | Typography, loaded from Google Fonts | Optional presentation dependency |
| Font Awesome | CDN URL requests `6.0.0` | UI icons, loaded from cdnjs | Optional presentation dependency |
| `tesseract-ocr/` Windows binaries and libraries | Version not established from source | Bundled Tesseract command-line and runtime files are present, but application code does not invoke them | Not shown to be required by this implementation |

There is no `package.json`, CMake file, Makefile, Visual Studio project/solution, Python dependency file, or other authoritative build manifest in the inspected project tree. The existing `cpp_web_server.exe` and `server.exe` are binaries; their source provenance and build options are unknown. No reliable build command can be asserted from the repository evidence alone.

## 4. Repository Structure

The following is a meaningful, non-generated-file view of the inspected root:

```text
Mini Google Search Engine/
├── cpp_web_server.cpp       # C++ search engine, API handlers, socket server, main()
├── cpp_web_server.exe       # Existing compiled Windows executable; not run or verified
├── server.exe               # Additional executable; source/provenance not established
├── index.html               # Browser page structure and controls
├── script.js                # Frontend event handlers, fetch calls, result rendering
├── styles.css               # Visual styling and responsive behavior
├── logo.png                 # Frontend logo asset
├── Docs/                    # Search corpus of .txt documents
├── data/
│   ├── users.json           # Account records; contains password field per source schema
│   └── search_history.json  # Per-email history records per source schema
├── uploads/                 # Image files currently present; no upload API found
├── tesseract-ocr/           # Bundled Windows OCR executables, DLLs, docs, and tessdata
│   ├── doc/
│   └── tessdata/
├── c++_debug.log            # Small local debug log; not an application contract
├── setup_instructions.md    # Setup notes that conflict with the present file layout
└── PROJECT_INTELLIGENCE_REPORT.md
```

`Docs/` contains a large set of topical text files (for example `technology.txt`, `sports.txt`, `biology.txt`, `climate_science.txt`, and `programming_concepts.txt`) plus a few short test/demo files. The C++ indexer enumerates files ending in `.txt`. File enumeration order is not explicitly sorted.

### Important source files

#### `cpp_web_server.cpp`

This is the entire visible backend and algorithm implementation (about 2,431 lines). It is organized into:

- Lines 1–62: standard/platform includes, Windows/POSIX socket and filesystem macros.
- Lines 64–613: Bloom filter, trie, radix tree, LRU cache, simplified B+ tree, Fenwick tree, and variable-byte/delta encoder.
- Lines 614–810: classical simulations of Grover search, quantum-style score ranking, and a quantum-walk-inspired graph calculation.
- Lines 811–874: custom polynomial-based query hash and a “ZKP” demonstration.
- Lines 875–947: document-term graph and PageRank.
- Lines 948–2,104: `User` and `QuantumMiniSearchEngine`, including indexing, ranking, persistence, and API response serialization.
- Lines 2,105–2,416: `CppWebServer`, HTTP parsing/dispatch, static-file response handling.
- Lines 2,417–2,431: `main()`, which starts the server on port `8000`.

The server serves the frontend and owns one `QuantumMiniSearchEngine` instance. It is the central dependency for every browser feature. Relative file paths mean the process working directory must be the project root for `Docs/`, `data/`, and frontend assets to resolve.

#### `index.html`

Defines the search field, suggestion dropdown, search buttons, history panel, result regions, login/signup entry points, image and microphone controls, and modal container. It loads `styles.css`, `script.js`, and third-party CDN resources. The head markup contains a nested `<head>` element, which is invalid HTML structure and should be corrected if the page shell is revised.

#### `script.js`

Owns browser-side state (`currentUser`, `isLoggedIn`, `searchHistory`), DOM event setup, fetch calls, search result rendering, authentication forms, history UI, OCR, voice recognition, and modal helpers. Its API contract is tightly coupled to response property names emitted by `cpp_web_server.cpp`.

#### `styles.css`

Styles the page and interactive states. No CSS framework, bundler, or preprocessing configuration was found.

#### `setup_instructions.md`

Contains an intended setup guide and feature descriptions. It describes a `frontend/`, `backend/`, and `server/` directory layout, Python server, and `mini_search_api.cpp`, none of which appear at the project root. Use the actual source as the current implementation authority; the guide needs reconciliation before being treated as operational documentation.

#### `Docs/`

Plain-text corpus, read at runtime. Each `.txt` file becomes a document indexed in memory; the filename is returned as the result identifier/display source. Adding/removing corpus documents requires an index build or refresh.

#### `data/users.json` and `data/search_history.json`

Runtime persistence targets encoded by `USERS_FILE` and `SEARCH_HISTORY_FILE` in `QuantumMiniSearchEngine`. Records are read/written with hand-written string parsing/serialization. The report does not include the current file contents.

#### `uploads/` and `tesseract-ocr/`

Image files are present under `uploads/`; the frontend OCR flow selects a local file in the browser and calls Tesseract.js. No server-side upload route or source-code reference to `uploads/` was found. The `tesseract-ocr/` directory contains a Windows Tesseract distribution and related runtime libraries, but the web code shown uses a CDN-hosted JavaScript library and does not call the local executable.

## 5. High-Level Architecture

```mermaid
flowchart LR
    U[Browser user] --> HTML[index.html]
    HTML --> JS[script.js]
    JS -->|HTTP JSON requests| HTTP[CppWebServer<br/>port 8000]
    HTTP --> Engine[QuantumMiniSearchEngine]
    Engine -->|startup / refresh| Corpus[Docs/*.txt]
    Engine --> Index[In-memory inverted index<br/>TF tables, tries, graph, scores]
    Engine -->|read/write| Users[data/users.json]
    Engine -->|read/write| History[data/search_history.json]
    HTTP -->|static GET| Assets[index.html, CSS, JS, logo, documents]
    JS -->|browser-side OCR| OCR[Tesseract.js CDN]
    JS -->|browser API, if supported| Voice[SpeechRecognition]
```

There is no separate backend service layer, ORM, SQL database, external search provider, or persistent search index in the inspected source. The single C++ process performs HTTP parsing, routing, business logic, persistence, and static file serving.

### Process lifecycle

1. `main()` constructs `CppWebServer`. The server object constructs `QuantumMiniSearchEngine`.
2. The engine ensures `data/`, `uploads/`, and `Docs/` directories exist, loads account and search-history JSON, then builds its index from `Docs/*.txt`.
3. Indexing divides document IDs into four shards and uses `std::async` tasks to read and tokenize shard documents. Per-shard posting lists are merged into shared index maps after tasks complete.
4. `server.start(8000)` initializes Winsock on Windows, creates a TCP socket, binds it to `INADDR_ANY`, and listens with backlog 10.
5. `server.run()` accepts one client, reads one request buffer, dispatches it, sends one response, and closes that client. This loop is synchronous: requests are not serviced concurrently.
6. The browser loads the page and requests `/api/current-user`; user actions issue search, suggestion, history, analysis, or account requests.

```mermaid
sequenceDiagram
    participant Browser
    participant Server as CppWebServer
    participant Engine as QuantumMiniSearchEngine
    participant Corpus as Docs/*.txt
    Browser->>Server: GET /
    Server-->>Browser: index.html
    Browser->>Server: GET /api/current-user
    Server->>Engine: getCurrentUserInfo()
    Engine-->>Server: JSON user state
    Server-->>Browser: JSON
    Browser->>Server: POST /api/search {query}
    Server->>Engine: searchJSON(query)
    Engine->>Engine: tokenize, retrieve candidates, score and rank
    Engine-->>Server: JSON results/snippets/metadata
    Server-->>Browser: JSON response
    Browser->>Browser: render result list and optional analysis panels
```

## 6. Search Index and Core Data Flow

### Corpus ingestion and indexing

`loadFilesFromDocsFolder()` enumerates `.txt` names under `Docs/` and stores paths such as `Docs/technology.txt`. It uses `FindFirstFileA` on Windows and `opendir/readdir` on POSIX.

`buildIndexParallel()`:

1. Sets document IDs from the current file enumeration.
2. Allocates per-document content, term-frequency maps, and token counts.
3. Distributes documents round-robin across four shard vectors.
4. Launches four async workers. Each reads its assigned text, tokenizes it, counts term frequencies, and writes its document-specific slots.
5. Merges each shard's term-to-document postings and document-frequency counts, then sorts posting lists by document ID.
6. Computes mean document length.
7. Populates the autocomplete trie and radix tree, Bloom filter, B+ tree, and compressed posting lists.
8. Builds a document graph from terms shared by document pairs, then calculates PageRank.

Tokenization splits on stream whitespace, strips `std::ispunct` characters, lowercases, and drops tokens of length one. There is no stemming, stop-word list, language detection, or Unicode-aware tokenizer evident in the code.

### Search request

`searchJSON(rawQuery)` is the ordinary search pipeline:

1. Lowercase the query and check the mutex-protected LRU cache keyed by the normalized query.
2. Build the index on demand only if `numDocs == 0`.
3. Tokenize the query. Empty token lists return an empty result response.
4. Collect postings for each token and retain documents with a match count at least equal to the query token count. This is intended as AND semantics (all terms must be present).
5. If no candidates are found, attempt a B+ tree fallback and test term-frequency maps for every query term.
6. If still no matches, optionally suggest a spelling correction for exactly one token, add the query to the logged-in user's history, and return no results.
7. For each candidate, compute TF-IDF, cosine similarity, and BM25 vectors; calculate an interference-style combined quantum score and a quantum-walk score on the candidate subgraph.
8. Combine BM25, TF-IDF, cosine, quantum ranking, walk ranking, and a file-order-derived temporal score with weights `0.30`, `0.20`, `0.15`, `0.20`, `0.10`, and `0.05`, respectively. Divide by the maximum of the listed scores or a small floor, then multiply by 100.
9. Sort descending, retain at most 20 results, and run a Grover-style simulation to mark the leading result.
10. Build snippets and JSON containing display names, scores, result flags, search timing, quantum metadata, and the raw query. Cache the response and record history if a current user is set.

### Scoring methods

- **TF-IDF:** term frequency is per-document frequency divided by document token count; IDF is `log((1 + numDocs)/(1 + df)) + 1`.
- **Cosine similarity:** calculates a query/document TF-IDF-like dot product normalized by document and query vector lengths.
- **BM25:** uses `k1 = 1.5` and `b = 0.75`, with average document length computed during indexing.
- **Spelling correction:** for single-token misses of at least three characters, scans vocabulary terms with similar length and first character, then chooses the closest Levenshtein distance below three.
- **Temporal signal:** index position is treated as a proxy for recency; later-enumerated files receive a value in `[0.8, 1.0]`. It is not based on file metadata or content dates.
- **Graph/PageRank:** document pairs are connected if they share more than two distinct terms; edge weight is `log(1 + sharedTermCount)`. PageRank uses damping 0.85 and up to 50 iterations.

### Algorithm inventory and practical role

| Component | Source location | Role in current code |
|---|---|---|
| `BloomFilter` | `cpp_web_server.cpp`, lines 64–114 | Populated during indexing; used to calculate/report an estimated false-positive rate, but not consulted to filter normal lookups |
| `Trie` | lines 116–197 | Supplies autocomplete suggestions, sorted by accumulated term frequency |
| `RadixTree` | lines 199–305 | Prefix check is performed during suggestions and logged; returned suggestions still come from the trie |
| `LRUCache<K,V>` | lines 307–408 | Caches serialized search responses, capacity 256, with a mutex around cache operations |
| `BPlusTree` | lines 410–513 | Receives term/document insertions and is a fallback lookup; implementation notes state leaf split propagation is omitted |
| `FenwickTree` | lines 515–545 | Defines update, prefix, and range sums; no use in the search-engine path was identified |
| `VByteEncoding` | lines 547–612 | Encodes delta document IDs for reported compression statistics; compressed lists are not used for retrieval |
| `QuantumSearchEngine` | lines 614–809 | Classical complex-vector/amplitude calculations for demonstration, ranking, and analysis metadata |
| `PostQuantumCrypto` | lines 811–873 | Custom deterministic polynomial hash and commitment/proof-shaped demonstration; not a standard cryptographic primitive |
| `DocumentGraph` | lines 875–946 | Builds document similarity graph and classic iterative PageRank scores |
| `QuantumMiniSearchEngine` | lines 958–2103 | Owns corpus, index, retrieval pipeline, user state, persistence, and JSON response builders |

## 7. API and Contract Inventory

All API paths are dispatched by string matching inside `CppWebServer::run()` (approximately lines 2,213–2,415). There is no router library, middleware chain, formal OpenAPI schema, or HTTP authentication middleware.

| Method and path | Request | Purpose and handler | Response / notable behavior |
|---|---|---|---|
| `GET /api/current-user` | None | Return `getCurrentUserInfo()` | `{loggedIn:false}` or logged-in name/email JSON |
| `POST /api/search` | JSON string field `query` | `searchJSON(query)` | `results`, `hasResults`, `correction`, `originalQuery`, `totalCandidates`, `quantum`, `searchTimeMs`; empty/malformed requests may produce no response because the dispatch branch does not assign one |
| `GET /api/suggestions?q=...` | URL query parameter `q` | `suggestJSON(prefix)` | Array of `{text, freq, type}` from trie; limit 8 |
| `GET /api/quantum-analysis?q=...` | URL query parameter `q` | `quantumAnalysisJSON(query)` | Query, relevant document count, Grover simulation, post-quantum demonstration fields, Bloom/compression/index metrics |
| `GET /api/concept-map?q=...` | URL query parameter `q` | `conceptMapJSON(query)` | `{query, concepts}`; each query term maps to up to five co-occurring terms |
| `POST /api/login` | JSON string fields `email`, `password` | `loginUser(email,password)` | `{success, message}`; status 200 or 401 |
| `POST /api/register` | JSON string fields `firstName`, `lastName`, `email`, `password` | `registerUser(...)` | `{success}` or `{success:false,message}`; status 200 or 409 |
| `POST /api/logout` | None | `logoutUser()` | `{success:true}`; clears the single process-wide current email |
| `GET /api/search-history` | None | `getSearchHistoryJSON()` | Array of `{query}` for the current process-wide user, otherwise `[]` |
| `POST /api/clear-history` | None | `clearSearchHistory()` | `{success:true}`; operates on current user if set |
| `POST /api/extract-sentences` | JSON string fields `filename`, `searchTerm` | `extractSentencesWithTerm(filename,term)` | Array of `{sentence, occurrences}`; reads `filename` directly as a filesystem path |
| `POST /api/refresh-index` | None | `refreshIndex()` | `{success:true,message}`; no authentication check |
| `OPTIONS *` | Browser preflight | CORS preflight response | Allows `GET,POST,OPTIONS` and `Content-Type` from any origin |
| `GET /` and other `GET` paths | Path after leading slash | Static file reader from process working directory | File bytes and inferred content type; any path containing `..` is changed to `index.html`; missing files return 404 |

### Search result data shape

The ordinary successful search response includes:

```json
{
  "correction": "",
  "originalQuery": "sample",
  "hasResults": true,
  "totalCandidates": 2,
  "quantum": {
    "groverIterations": 1,
    "groverProbability": 0.75,
    "groverExplanation": "...",
    "zkpCommitment": "...",
    "pqHash": "...",
    "walkSteps": 5,
    "rankingMethod": "..."
  },
  "searchTimeMs": 2.0,
  "results": [
    {
      "filename": "Docs/sample.txt",
      "displayName": "sample",
      "occurrences": 42,
      "snippet": "...",
      "scores": {
        "final": 42.0,
        "bm25": 0.0,
        "tfidf": 0.0,
        "cosine": 0.0,
        "quantum": 0.0,
        "pagerank": 0.0
      },
      "isGroverTop": true
    }
  ]
}
```

Numbers above are illustrative shape examples, not measured output. On no-match results, the response has an empty `results` array and possibly a `correction`. The `occurrences` property is actually an integer-cast final ranking score, not a literal count of term occurrences.

### HTTP parsing caveat

Requests are parsed manually from one `recv()` into a fixed-size buffer. JSON extraction searches for the literal pattern `"key":"value"` and stops at the next quote; it is not a JSON parser and does not properly handle escaped quotes, arbitrary whitespace, or structured values. URL decoding uses `stoi` on percent sequences and has no explicit malformed-input response. The implementation does not visibly parse `Content-Length` or loop to read a full body.

## 8. Data Model and Persistence

There is no relational database, ORM, schema migration, or server-side document metadata table. The search corpus is represented in memory; account and history state are stored in files.

### In-memory document/index entities

| Structure | Important fields | Purpose |
|---|---|---|
| Document arrays | `fileNames`, `docContents`, `docLengths` indexed by integer `docId` | Keep filename, source text, and token length for each corpus document |
| `termFreq` | Per-document `unordered_map<string,int>` | Term frequency by document |
| `invertedIndex` | Term → vector of `(docId, frequency)` | Candidate retrieval and document frequency calculation |
| `docFreq` | Term → number of containing documents | IDF and BM25 |
| Autocomplete structures | Trie and radix tree nodes with children, terminal flag, word/frequency | Prefix lookup and frequency-ranked suggestions |
| `DocumentGraph` | Weighted adjacency matrix and PageRank scores | Similarity links and graph-based ranking signal |
| `User` | `firstName`, `lastName`, `email`, `password`, `searchHistory` | In-process account and history representation |

### File-backed JSON

- `data/users.json`: array of account objects with `firstName`, `lastName`, `email`, and `password` string fields. The implementation compares submitted passwords directly to stored strings. If the file is absent, the code creates a demonstration user and saves it.
- `data/search_history.json`: array of objects with an `email` and `history` string array. Search history is capped at 20 entries per user, with most recent at the front; duplicate exact queries are moved to the front.

The JSON is manually parsed by finding literal key strings and quoted substrings and is manually serialized. It is therefore sensitive to escaped quotes and does not provide robust malformed-file handling. File-open failures in save functions are silently ignored.

## 9. Frontend Behavior and Module Interactions

1. On DOM ready, `script.js` creates modal state, wires search/camera/microphone and document-level click handlers, and calls `/api/current-user`.
2. Typing in the search box requests `/api/suggestions`; an empty field may show recent searches when logged in.
3. Search submission POSTs `{query}` to `/api/search`, parses JSON, and renders a result list, spelling correction, scores, snippets, or analysis controls.
4. Clicking a result opens the full source document; “Extract Sentences” submits the filename and query to `/api/extract-sentences`.
5. Search-history UI uses the history endpoints. The UI's individual remove control calls `removeFromSearchHistory()`, but that function only reloads history; no remove endpoint exists.
6. The OCR button opens a browser file picker, runs `Tesseract.recognize(file, "eng")`, truncates extracted text to 200 characters, and submits it as a normal search query. No image bytes are sent to the C++ server.
7. Voice search uses the browser speech-recognition API when available and then triggers normal search.

The frontend does some HTML escaping before rendering, but creates many fragments through `innerHTML` and inline event-handler attributes. The escaping helper is not a context-aware encoder for JavaScript-in-HTML attributes; user- or corpus-derived values should not be considered safe solely because `escapeHtml()` is called.

## 10. Configuration, Runtime, and External Integrations

### Configuration values

| Value | Source | Meaning | Required? |
|---|---|---|---|
| Port `8000` | `main()` calls `start(8000)` | TCP listening port | Required for the current entry point; not configurable in code |
| `Docs/` | `loadFilesFromDocsFolder()` | Corpus directory relative to current working directory | Required for search corpus; an empty or unreadable directory yields no indexed documents |
| `data/users.json` | `USERS_FILE` | Account persistence path | Optional file; created/initialized by code if missing |
| `data/search_history.json` | `SEARCH_HISTORY_FILE` | History persistence path | Optional file; read/written as needed |
| `uploads/` | `ensureDataDirectory()` creates it | Directory creation only in visible backend | No active upload feature identified |
| CDN resources | URLs in `index.html` | Tesseract.js 4.0.3, Roboto, Font Awesome 6.0.0 | Optional integrations; OCR and presentation resources fail if unavailable; network/privacy effects are not documented |

No environment variables, command-line flags, configuration file, database URL, cloud credentials, or deployment settings were found. Paths are relative to the process working directory. The only external services observed are the browser-loaded CDNs and (if supported) browser-provided speech recognition; no backend external API integration was identified.

### Run/build instructions supported by evidence

- The current source entry point hard-codes port 8000 and expects the project root as the working directory.
- A prebuilt `cpp_web_server.exe` exists, but it has not been run or validated. Because of that, no verified launch outcome is claimed.
- There is no authoritative build manifest or tested compile command. The source requires socket libraries/platform headers and C++17-or-newer language features; exact compiler flags and portability are unverified.
- `setup_instructions.md` commands refer to files and folders absent from this project snapshot, including a Python `server.py` and `backend/mini_search_api.cpp`. Do not follow those commands without reconciling the project first.
- No test command is available from repository configuration, and tests were not executed.

## 11. Security, Reliability, and Performance Observations

These are static observations from inspected code, not results of penetration testing. The project should be treated as a local demonstration, not exposed to an untrusted network in its current form.

| Severity / area | Evidence | Potential impact |
|---|---|---|
| High — plaintext credentials | `User.password`; `loadUsers`, `saveUsers`, `loginUser`, and `registerUser` (around lines 948, 1,347–1,400, 1,979–2,002) store and compare password strings directly. Missing user file causes a demo account to be created. | A read of `data/users.json` exposes passwords; a known demo credential may remain enabled. Do not expose this service or reuse passwords. |
| High — no real session/auth boundary | `currentUserEmail` is one field on the single engine (lines 994–1,002); login/logout mutate it globally. API routes do not validate an identity token/session. `GET /api/search-history`, `POST /api/clear-history`, and `POST /api/refresh-index` are callable without authentication checks in the router. | All clients share one process-wide login identity; users can affect or view state intended for another user, and anonymous callers can invoke state-changing/expensive operations. |
| High — client-controlled file path | `/api/extract-sentences` takes `filename` from the JSON body and passes it to `ifstream` in `extractSentencesWithTerm()` (around lines 2,360–2,373 and 2,055–2,098). No allowlist or canonical-path check appears there. | A caller may cause the process to read files outside `Docs/` and return matching text. The static-file handler's separate `..` check does not protect this route. |
| High — network exposure and plaintext HTTP | Server binds `INADDR_ANY` (around lines 2,192–2,203), returns plain HTTP, and permits `Access-Control-Allow-Origin: *` (response construction and OPTIONS handler around lines 2,135–2,145 and 2,234–2,241). | If reachable beyond loopback, credentials and user traffic are unencrypted; broad CORS increases the set of browser origins able to call it. |
| Medium — HTML/JavaScript rendering contexts | `script.js` uses `innerHTML` and builds inline `onclick` handlers with values passed through `escapeHtml()` (for example result rendering and modal generation around lines 278–411 and 602–698). | HTML escaping is not sufficient for JavaScript string/attribute contexts. Untrusted query or document text may create DOM/script injection paths; verify and replace with safe DOM APIs/context-specific encoding. |
| Medium — fragile HTTP/JSON parsing | `CppWebServer::run()`, `extractJsonValue()`, and `urlDecode()` (around lines 2,149–2,177 and 2,213–2,415). | Malformed, partial, escaped, or oversized input may be parsed incorrectly, cause exceptions (e.g. invalid percent escapes), or fail without a well-formed response. |
| Medium — synchronous request processing | `run()` handles one accepted socket at a time and does one `recv()`/`send()` (around lines 2,213–2,415). | A slow or blocked client can prevent other clients from being served; partial reads/writes and HTTP keep-alive/chunking are not handled. |
| Medium — index refresh consistency | `refreshIndex()` calls `buildIndexParallel()`, but the rebuild clears some core maps while existing trie, radix tree, B+ tree, Bloom filter, compressed postings, and query cache are not comprehensively reset (around lines 1,062–1,227 and 1,525–1,533). | Removing/changing corpus terms can leave stale suggestions/index data or cached results. |
| Medium — simplified B+ tree split | `splitAndInsert()` creates and links a leaf but does not propagate separator keys to a parent; comments explicitly call this a demo truncation (around lines 421–475). | After a split, searches still descend from the original leaf root and may not find terms in later leaves; fallback lookup is unreliable for larger vocabularies. |
| Low/Medium — manually serialized persistence | User/history parsing finds delimiters rather than using a JSON parser; save failures return silently (around lines 1,347–1,465). | Quotes, backslashes, malformed files, or write failures can corrupt or lose accounts/history without a visible error. |
| Performance — dense graph algorithms | Graph construction checks document pairs and shared terms; PageRank loops over nodes and recomputes weighted out-degree inside nested loops (around lines 875–932). | Cost and memory grow rapidly with corpus size; the adjacency matrix alone is quadratic in document count. |
| Correctness — duplicated query tokens | Candidate match count increments once per posting occurrence of each query token and is compared with the token-list length (around lines 1,553–1,579). | Repeated query words can require more occurrences of a document than it contains and incorrectly produce no exact result. |
| Correctness — history controls | Frontend `removeFromSearchHistory()` only calls `loadSearchHistory()`; server exposes clear-all but no per-item deletion endpoint (around lines 819–824 in `script.js`; API routes around lines 2,347–2,359). | Individual remove buttons appear to work but leave history unchanged. |

Other reliability limitations:

- The LRU cache is the only clearly mutex-protected shared structure. The server's synchronous request loop currently reduces simultaneous access, but does not make the design suitable for a threaded server without protecting engine state.
- A cache hit is returned before any check for changed corpus contents. Index refresh does not visibly clear the cache.
- File access and JSON writes use relative paths and do not surface many I/O failures.
- `extractSentencesWithTerm()` treats only `.` as a sentence delimiter; question marks, exclamation marks, abbreviations, and line structure are not handled as sentence boundaries.
- The result field named `occurrences` contains a cast ranking score rather than actual token occurrence count.
- The graph PageRank signal is included in output/scoring; temporal recency is based on filesystem enumeration order, so it may vary between platforms or runs.
- The UI loads several third-party scripts/styles/fonts from CDNs. Their availability, integrity pinning, privacy behavior, and offline fallback are not configured in the project.

## 12. Testing, Limitations, and Unknowns

### Testing

No automated test files or test harness configuration were found in the inspected project inventory. No test, build, or runtime command was executed. Therefore, buildability, runtime behavior, endpoint responses, and browser compatibility remain unverified.

### Known implementation limitations

- Single C++ translation unit with engine, networking, persistence, and endpoint response serialization combined.
- In-memory index must be rebuilt at startup; no durable index or incremental update mechanism.
- Corpus is only `.txt`; no configurable file formats or metadata schema.
- No documented, enforced maximum query length beyond socket buffer constraints.
- No robust HTTP or JSON parsing library.
- No authorization/session isolation, password hashing, TLS, or rate limiting.
- “Quantum” and “post-quantum” routines are educational classical simulations, not production cryptographic/search guarantees.
- Several data structures are demo-only, incomplete, or not used by standard search.
- No structured logging framework; console output is used.
- No deployment, packaging, CI, or environment configuration was found.

### Setup/documentation conflict

`setup_instructions.md` describes `frontend/`, `backend/`, `server/`, `server.py`, and `mini_search_api.cpp`, as well as copying frontend assets into a root directory. The actual snapshot instead has root-level `index.html`, `styles.css`, `script.js`, and `cpp_web_server.cpp`, with no listed Python server or referenced C++ API source file. The instructions also claim a C++ fallback arrangement that cannot be verified from the current source. Treat those sections as outdated or from another project revision.

### Unverified or intentionally uninspected items

- Prebuilt binaries (`cpp_web_server.exe`, `server.exe`) were not run; their relationship to the visible source is unknown.
- `data/users.json` values were not inspected to avoid exposing credentials or personal data. Source indicates passwords are stored in plaintext.
- Contents of every corpus text file and uploaded image were not individually analyzed; their directory names/extensions and the indexer's file-selection behavior were inspected.
- Exact Tesseract distribution version was not established; only the Tesseract.js version in the HTML CDN URL is explicit.
- Cross-platform compilation is not verified, especially Windows/POSIX type and socket API compatibility.

## 13. Feature Implementation Map

| Feature | User problem / trigger | Frontend and handler | Processing and data | Known caveats / files affected |
|---|---|---|---|---|
| Full-text search | User enters text and submits | `index.html` search input/buttons; `script.js::performSearch()`; `POST /api/search`; `QuantumMiniSearchEngine::searchJSON()` | Tokenize; AND candidate selection; TF-IDF, cosine, BM25, quantum-inspired score, graph score; snippets and JSON response | Repeated terms can affect candidate selection; ranking and result fields are tightly coupled between C++ and JS. |
| Autocomplete | User types a prefix | `script.js::showSuggestions()`; `GET /api/suggestions`; `suggestJSON()` and `Trie::suggest()` | Prefix traverse, collect terminal words, sort by frequency, return at most eight | Radix tree only confirms/logs prefix; suggestions are from trie. |
| Spelling suggestion | Single-token search has no result | `searchJSON()`, `spellCorrect()`, frontend correction buttons | Vocabulary scan with Levenshtein distance; corrected query is resubmitted by JS | Only single terms, length >=3, same first character, distance threshold; no correction on multi-term query. |
| Search result viewing | User selects a result title | `script.js::viewFullFile()` and modal; static GET handled in `CppWebServer` | Fetch result filename, fallback to `Docs/<basename>`, display source and download | Static access is relative to server working directory; UI uses HTML strings/inline handlers. |
| Sentence extraction | User clicks extraction on a result | `script.js::extractSentences()`; `POST /api/extract-sentences`; `extractSentencesWithTerm()` | Read named file, split at period, case-insensitive substring matches, count instances, sort by count | Frontend login gate is not server authorization. Client-supplied file path has no `Docs/` allowlist. |
| Search history | Logged-in user searches/views history | JS `loadSearchHistory`, history panel; `/api/search-history`, `/api/clear-history`; engine persistence methods | C++ `searchJSON()` adds to current user's history, max 20; JSON stored on disk | Current user is process-global; no session identity; individual remove UI is nonfunctional. |
| Account management | User opens sign-in/sign-up forms | JS modal forms; `/api/login`, `/api/register`, `/api/logout`, `/api/current-user` | User records in `data/users.json`; direct string password comparison | Plaintext passwords, demo fallback user, no cookies/tokens/session IDs, global login state. |
| Concept map | User clicks concept-map control on a result | `script.js::showConceptMap()`; `GET /api/concept-map`; `conceptMapJSON()` | For each query token, accumulate co-occurring term frequencies across documents and return top five | In-memory index only; unordered map means ordering between different concept keys is not guaranteed. |
| Quantum analysis | User opens analysis panel | `script.js::showQuantumPanel()`; `GET /api/quantum-analysis`; `quantumAnalysisJSON()` | Computes simulation metrics, compression/Bloom/index statistics, and a shaped commitment/proof output | Classical demo logic; not actual quantum speedup or cryptographic privacy. |
| OCR-to-search | User selects an image via camera icon | `script.js::handleImageSearch()` and `processImageWithOCR()`; Tesseract.js CDN | Browser OCR in English; trim, truncate at 200 characters, submit as query | Depends on CDN and browser resources; no server upload; actual reverse image search is not implemented. |
| Voice-to-search | User clicks microphone icon | `script.js::handleVoiceSearch()` | Browser SpeechRecognition/WebKitSpeechRecognition yields transcript, then regular search | Browser/vendor support varies; no backend voice service. |
| Refresh corpus index | External/API caller requests refresh | `POST /api/refresh-index`; `refreshIndex()` / `buildIndexParallel()` | Reload all `.txt` filenames and rebuild core index/graph | No authorization; derived structures and query cache are not fully reset. |

## 14. Context for Future AI Assistance

### Concise technical summary

This is a Windows-oriented, single-binary C++ local search application. `cpp_web_server.cpp` contains both a minimal raw-socket HTTP server and the search engine. It reads `Docs/*.txt` into memory, builds a sharded inverted index and related structures, and serves a plain browser UI from root-level HTML/CSS/JS files. Account and history data are file-backed JSON. The main visible feature contract is the direct API coupling between `script.js` and route handlers inside `CppWebServer`.

### Main execution and data flow

```text
main()
  -> CppWebServer
      -> QuantumMiniSearchEngine constructor
          -> ensure data directories
          -> load users and histories
          -> load Docs/*.txt
          -> parallel tokenization/index merge
          -> build term structures and document graph
      -> listen on port 8000
      -> accept one request at a time
          -> dispatch API/static route
          -> engine method returns manually serialized JSON
          -> send HTTP response

Browser:
  index.html + styles.css + script.js
    -> /api/current-user on startup
    -> suggestions while typing
    -> /api/search on submit
    -> render snippets/results/metadata
    -> optional concept, analysis, history, sentence extraction,
       OCR, or voice workflows
```

### Key files to inspect first for new work

1. [`cpp_web_server.cpp`](./cpp_web_server.cpp): route dispatch, JSON request extraction, C++ engine behavior, persistence, and network exposure are all here.
2. [`script.js`](./script.js): determines browser request methods/bodies and consumes server response fields; update this alongside any API contract change.
3. [`index.html`](./index.html): DOM IDs, buttons, modal container, resource loading, and screen structure.
4. [`styles.css`](./styles.css): presentation and responsive behavior for new components.
5. [`Docs/`](./Docs/): runtime corpus; changes can affect index size, term vocabulary, ranking, and snippets.
6. [`setup_instructions.md`](./setup_instructions.md): useful as historical intent only; verify every described file/command against the current root.

### Interfaces and change impact

- API routes are string checks in `CppWebServer::run()`; route changes need a matching frontend `fetch()` update.
- API JSON is hand-assembled in engine methods; response field changes need matching result rendering and analysis panel updates.
- Filenames are the shared identifier from indexer through result UI, file fetch, and sentence extraction.
- The current engine's user state is global to the process, not associated with a network client. Do not build new account-specific behavior on the assumption of separate sessions.
- Corpus changes affect postings, suggestions, graph ranking, temporal ordering, cache validity, and compressed/index metrics.
- `refreshIndex()` is not a clean reset; any index lifecycle feature should inspect and fix how every derived structure and cache is reset.
- Filesystem behavior assumes current working directory is the repository root.

### Build, run, and test guidance

- The source entry point listens on port `8000`.
- No working build command is documented by the current project files, and no build was performed. First identify the intended compiler/toolchain and build flags; preserve the C++17-or-newer requirement and link Winsock on Windows.
- A binary is present but unverified. Do not treat it as proof that the visible source compiles or matches.
- No test suite or test command was found. Add targeted tests around tokenization, candidate matching, scoring, refresh behavior, account/session handling, path validation, and HTTP parsing before relying on changes.
- Keep all relative directories (`Docs`, `data`, UI assets) available from the server process working directory.

### Critical assumptions to verify before proposing a change

- Whether this is intended strictly for local single-user demonstration or for network-accessible multi-user deployment.
- Which executable (`cpp_web_server.exe` or `server.exe`) corresponds to the currently visible C++ source.
- Which compiler/IDE and C++ language mode are intended.
- Whether the setup guide is stale or whether files from a different branch/revision are missing.
- Whether account records and search history contain real personal data. Avoid printing their values in logs or generated documentation.
- Whether expected search semantics are AND across all terms, OR across terms, or phrase-aware; current source implements intended AND semantics.
- Whether “quantum” and “post-quantum” are required only as educational demonstrations or are being mistaken for production guarantees.

### Project vocabulary

| Term | Meaning in this repository |
|---|---|
| `docId` | Integer position of a corpus file in the current `fileNames` vector |
| Posting / posting list | A term's list of `(docId, frequency)` entries in `invertedIndex` |
| `df` / document frequency | Number of corpus documents containing a term |
| Shard | One of four round-robin document groups indexed in an async worker |
| `autoTrie` | Trie actually used to create autocomplete suggestions |
| Radix confirmation | Prefix check logged from `radixTree`; not the source of returned suggestions |
| Quantum ranking / Grover / quantum walk | Classical numerical simulations on CPU; labels do not imply quantum hardware or asymptotic quantum speedup |
| Post-quantum hash / ZKP | Custom polynomial-hash and commitment/proof-shaped demo values; not verified cryptographic primitives |
| Temporal decay | A score derived from file enumeration index, not actual age |
| “Occurrences” | UI/result property populated from an integer-cast final score, not exact count of query occurrences |

### Information requiring original-environment inspection

The report cannot establish the build flags, binary/source correspondence, successful startup, browser runtime compatibility, actual runtime-generated account values, correctness on the full corpus, or expected deployment boundary. These require inspecting/running the original development environment with appropriate privacy and security safeguards.

## 15. Final Inspection Checklist

- [x] Created this report at the project root.
- [x] Inspected the complete source organization and core search/API code in bounded ranges.
- [x] Inspected frontend markup, JavaScript behaviors, stylesheet presence, corpus/data filenames, setup notes, and bundled OCR files.
- [x] Recorded the lack of an evident test/build/dependency manifest and did not claim tests pass.
- [x] Avoided reading account-data values and avoided copying credentials or other secret values.
- [x] Did not modify, delete, rename, or execute existing project files.
- [ ] Build/runtime/tests remain unverified.
