# Mini Google Search Engine

A local search application built with C++ and a browser-based HTML, CSS, and JavaScript interface. It indexes documents in `Docs/` and serves the search page and API from one C++ web server.

## Live demo

Deployed on Render: https://mini-google-search-engine-udry.onrender.com

## Features

- Search local `.txt`, `.md`, `.html`, and `.htm` documents.
- Rank results using an inverted index, TF-IDF, cosine similarity, BM25, and document graph signals.
- Get query suggestions using a Trie-based prefix lookup.
- Upload supported text documents to add them to the search index.
- View DAA/search metrics, concept maps, and semantic paths.
- Use account, search-history, voice-search, and image-to-text OCR interface features.

Some algorithm visualizations use classical simulations of quantum-inspired ideas; this project does not use quantum hardware.

## Requirements

- A C++17-compatible compiler (for example, MinGW-w64/GCC or Visual Studio 2022).
- A modern web browser.
- Internet access for optional CDN-hosted fonts, icons, and OCR library.

## Build and run

Run commands from the project root so the server can find `Docs/`, `data/`, and the frontend files.

### Windows with MinGW-w64

```powershell
g++ -std=c++17 cpp_web_server.cpp -o cpp_web_server.exe -lws2_32
.\cpp_web_server.exe
```

Or, if you are using the included executable:

```powershell
.\cpp_web_server.exe
```

### Windows with Visual Studio

Open a Developer Command Prompt in the project root and run:

```bat
cl /std:c++17 /EHsc cpp_web_server.cpp ws2_32.lib /Fe:cpp_web_server.exe
cpp_web_server.exe
```

### Linux

```bash
g++ -std=c++17 -pthread cpp_web_server.cpp -o cpp_web_server
./cpp_web_server
```

When the server starts, open **http://localhost:8000** in your browser. Stop it with `Ctrl+C`. If port `8000` is already in use, stop the other process using it before starting this server.

## Using the application

1. Enter a query and choose **Mini Google Search** (or press Enter).
2. Select a suggestion or a result to explore matching documents.
3. Use **Upload File** to add a non-empty `.txt`, `.md`, `.html`, or `.htm` file (maximum 1 MB).
4. Open **DAA Algorithm Lab** to view search-related algorithm metrics.
5. Add or remove documents in `Docs/` and restart the server to rebuild the index.

The OCR image-search feature uses Tesseract.js from a CDN and extracts text in the browser; it is not reverse image search. Voice search depends on browser speech-recognition support.

## Project layout

```text
.
├── cpp_web_server.cpp   # C++ search engine, HTTP server, and API
├── cpp_web_server.exe   # Included Windows executable
├── index.html           # Web page
├── script.js            # Browser behavior and API requests
├── styles.css           # Page styles
├── logo.png             # Logo asset
├── Docs/                # Searchable document corpus
├── uploads/             # Uploaded documents
└── data/                # Runtime account and search-history JSON files
```

## Notes

- The search index is built in memory when the server starts. Documents in `Docs/` and `uploads/` are indexed by the server.
- Runtime files are stored relative to the project root under `data/` and `uploads/`.
- Account and history persistence is intended for demonstration. Do not use real passwords or expose this server to the public internet.
- The server listens on port `8000` and serves both the frontend and API.
