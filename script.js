// Global variables
let currentUser = null;
let isLoggedIn = false;
let searchHistory = [];

// DOM Elements
const searchInput = document.getElementById("searchInput");
const suggestionsDropdown = document.getElementById("suggestionsDropdown");
const resultsSection = document.getElementById("resultsSection");
const resultsContainer = document.getElementById("resultsContainer");
const resultsCount = document.getElementById("resultsCount");
const loadingSpinner = document.getElementById("loadingSpinner");
const searchHistorySection = document.getElementById("searchHistory");
const historyItems = document.getElementById("historyItems");

// Initialize the application
document.addEventListener("DOMContentLoaded", function () {
  initializeApp();
  setupEventListeners();
  checkCurrentUser();
});

// Initialize application
function initializeApp() {
  createModals();
  updateUIForLoginState();
}

// Setup event listeners
function setupEventListeners() {
  if (searchInput) {
    searchInput.addEventListener("input", handleSearchInput);
    searchInput.addEventListener("focus", handleSearchFocus);
    searchInput.addEventListener("blur", handleSearchBlur);
    searchInput.addEventListener("keydown", handleSearchKeydown);
  }

  document.addEventListener("click", function (e) {
    if (!e.target.closest(".search-container")) hideSuggestions();
    if (!e.target.closest(".user-menu")) hideThreeDotsMenu();
    if (
      !e.target.closest(".search-history") &&
      !e.target.closest(".three-dots-menu")
    ) {
      if (searchHistorySection) searchHistorySection.style.display = "none";
    }
  });

  const cameraBtn = document.querySelector(".camera-btn");
  if (cameraBtn) cameraBtn.addEventListener("click", handleImageSearch);

  const micBtn = document.querySelector(".mic-btn");
  if (micBtn) micBtn.addEventListener("click", handleVoiceSearch);

  const uploadButton = document.getElementById("uploadFileButton");
  const uploadInput = document.getElementById("uploadFileInput");
  if (uploadButton && uploadInput) {
    uploadButton.addEventListener("click", () => uploadInput.click());
    uploadInput.addEventListener("change", uploadSelectedFile);
  }

  const daaButton = document.getElementById("daaLabButton");
  if (daaButton) daaButton.addEventListener("click", showDaaLab);

  const daaModal = document.getElementById("daaModal");
  if (daaModal) {
    daaModal.addEventListener("click", (event) => {
      if (event.target === daaModal) closeDaaLab();
    });
  }
}

// Check current user on page load
async function checkCurrentUser() {
  try {
    const response = await fetch("/api/current-user");
    const userInfo = await response.json();
    if (userInfo.loggedIn) {
      currentUser = userInfo;
      isLoggedIn = true;
      await loadSearchHistory();
      updateUIForLoginState();
    }
  } catch (error) {
    console.error("Error checking current user:", error);
  }
}

// Update UI based on login state
function updateUIForLoginState() {
  const authButtons = document.querySelector(".auth-buttons");
  const userAvatar = document.querySelector(".user-avatar");

  if (isLoggedIn && currentUser) {
    if (authButtons) authButtons.style.display = "none";
    if (userAvatar) {
      userAvatar.textContent = currentUser.firstName
        ? currentUser.firstName.charAt(0).toUpperCase()
        : "U";
      userAvatar.style.backgroundColor = "#4285f4";
      userAvatar.style.color = "white";
    }
    loadSearchHistory();
  } else {
    if (authButtons) authButtons.style.display = "flex";
    if (userAvatar) {
      userAvatar.textContent = "G";
      userAvatar.style.backgroundColor = "#f1f3f4";
      userAvatar.style.color = "#5f6368";
    }
    searchHistory = [];
    updateSearchHistoryUI();
  }
  updateThreeDotsMenu();
}

// Update three dots menu
function updateThreeDotsMenu() {
  const historyItem = document.querySelector(
    '.menu-item[onclick="toggleSearchHistory()"]',
  );
  const clearHistoryItem = document.querySelector(
    '.menu-item[onclick="clearSearchHistory()"]',
  );
  const logoutItem = document.getElementById("logoutMenuItem");
  const loginItem = document.getElementById("loginMenuItem");
  const signupItem = document.getElementById("signupMenuItem");

  if (isLoggedIn) {
    if (historyItem) historyItem.style.display = "flex";
    if (clearHistoryItem) clearHistoryItem.style.display = "flex";
    if (logoutItem) logoutItem.style.display = "flex";
    if (loginItem) loginItem.style.display = "none";
    if (signupItem) signupItem.style.display = "none";
  } else {
    if (historyItem) historyItem.style.display = "none";
    if (clearHistoryItem) clearHistoryItem.style.display = "none";
    if (logoutItem) logoutItem.style.display = "none";
    if (loginItem) loginItem.style.display = "flex";
    if (signupItem) signupItem.style.display = "flex";
  }
}

function toggleThreeDotsMenu() {
  const menu = document.querySelector(".three-dots-menu");
  if (menu) menu.classList.toggle("show");
}

function hideThreeDotsMenu() {
  const menu = document.querySelector(".three-dots-menu");
  if (menu) menu.classList.remove("show");
}

// Search input handlers
function handleSearchInput(e) {
  const query = e.target.value.trim();
  if (query.length > 0) {
    showSuggestions(query);
  } else {
    hideSuggestions();
    showRecentSearches();
  }
}

function handleSearchFocus() {
  const query = searchInput.value.trim();
  if (query.length === 0) showRecentSearches();
}

function handleSearchBlur() {
  setTimeout(hideSuggestions, 200);
}

function handleSearchKeydown(e) {
  if (e.key === "Enter") {
    performSearch();
  } else if (e.key === "Escape") {
    hideSuggestions();
    searchInput.blur();
  }
}

// Show suggestions
async function showSuggestions(query) {
  try {
    const response = await fetch(
      `/api/suggestions?q=${encodeURIComponent(query)}`,
    );
    const suggestions = await response.json();
    displaySuggestions(query, suggestions);
  } catch (error) {
    console.error("Error fetching suggestions:", error);
  }
}

function displaySuggestions(query, suggestions) {
  if (!suggestionsDropdown) return;
  suggestionsDropdown.innerHTML = "";
  if (suggestions.length === 0) {
    hideSuggestions();
    return;
  }
  suggestions.forEach((suggestion) => {
    const suggestionItem = document.createElement("div");
    suggestionItem.className = "suggestion-item";
    suggestionItem.innerHTML = `<i class="fas fa-search"></i><span>${escapeHtml(suggestion.text)}</span>`;
    suggestionItem.addEventListener("click", () => {
      searchInput.value = suggestion.text;
      performSearch();
    });
    suggestionsDropdown.appendChild(suggestionItem);
  });
  suggestionsDropdown.style.display = "block";
}

function showRecentSearches() {
  if (!suggestionsDropdown || !isLoggedIn || searchHistory.length === 0) {
    hideSuggestions();
    return;
  }
  suggestionsDropdown.innerHTML = "";
  const header = document.createElement("div");
  header.className = "suggestions-divider";
  header.textContent = "Recent searches";
  suggestionsDropdown.appendChild(header);
  searchHistory.slice(0, 5).forEach((historyItem) => {
    const suggestionItem = document.createElement("div");
    suggestionItem.className = "suggestion-item history-suggestion";
    suggestionItem.innerHTML = `
      <div><i class="fas fa-history"></i><span>${escapeHtml(historyItem.query)}</span></div>
      <button class="remove-suggestion-btn" onclick="removeFromSearchHistory('${escapeHtml(historyItem.query)}', event)"><i class="fas fa-times"></i></button>
    `;
    suggestionItem.addEventListener("click", (e) => {
      if (!e.target.closest(".remove-suggestion-btn")) {
        searchInput.value = historyItem.query;
        performSearch();
        hideSuggestions();
      }
    });
    suggestionsDropdown.appendChild(suggestionItem);
  });
  suggestionsDropdown.style.display = "block";
}

function hideSuggestions() {
  if (suggestionsDropdown) suggestionsDropdown.style.display = "none";
}

// Perform search
async function performSearch() {
  const query = searchInput.value.trim();
  if (!query) return;
  hideSuggestions();
  showLoading();
  try {
    const response = await fetch("/api/search", {
      method: "POST",
      headers: { "Content-Type": "application/json" },
      body: JSON.stringify({ query: query }),
    });
    const data = await response.json();
    displayResults(data);
    if (isLoggedIn) addToSearchHistory(query);
  } catch (error) {
    console.error("Search error:", error);
    displayError("Failed to perform search. Please try again.");
  } finally {
    hideLoading();
  }
}

async function performWebSearch() {
  const query = searchInput.value.trim();
  if (!query) {
    showNotification("Enter a search query first", "info");
    return;
  }
  hideSuggestions();
  showLoading();
  try {
    const response = await fetch("/api/web-search", {
      method: "POST",
      headers: { "Content-Type": "application/json" },
      body: JSON.stringify({ query: query, limit: 10 }),
    });
    const data = await response.json();
    if (!response.ok) {
      throw new Error(data.error || "Web search failed");
    }
    displayWebResults(data);
    if (isLoggedIn) addToSearchHistory(query);
  } catch (error) {
    console.error("Web search error:", error);
    displayError("Failed to perform web search. Please try again.");
  } finally {
    hideLoading();
  }
}

function displayWebResults(data) {
  const section = document.getElementById("resultsSection");
  const container = document.getElementById("resultsContainer");
  const count = document.getElementById("resultsCount");
  const imageResults = document.getElementById("imageSearchResults");
  if (!section || !container) return;
  const results = data.results || [];
  if (imageResults) imageResults.style.display = "none";
  if (count) count.textContent = `${results.length} web result${results.length === 1 ? "" : "s"} for "${searchInput.value.trim()}"`;
  if (!results.length) {
    container.innerHTML = `<div style="padding:24px;color:#64748b;">No web results found${data.error ? ` (${escapeHtml(data.error)})` : ""}.</div>`;
  } else {
    container.innerHTML = results.map((item) => `
      <div class="result-item" style="border:1px solid #e5e7eb;border-radius:12px;padding:16px;margin-bottom:14px;background:#fff;">
        <div style="font-size:12px;color:#059669;font-weight:600;margin-bottom:4px;">🌐 ${escapeHtml(item.source || "web")}</div>
        <a href="${escapeHtml(item.url)}" target="_blank" rel="noopener noreferrer" style="font-size:18px;color:#1a0dab;text-decoration:none;font-weight:600;">${escapeHtml(item.title)}</a>
        <div style="color:#006621;font-size:12px;margin:4px 0;word-break:break-all;">${escapeHtml(item.url)}</div>
        <div style="color:#4d5156;font-size:14px;line-height:1.5;">${escapeHtml(item.snippet || "")}</div>
      </div>`).join("");
  }
  section.style.display = "block";
  section.scrollIntoView({ behavior: "smooth", block: "start" });
}

async function uploadSelectedFile(event) {
    const input = event.target;
    const file = input.files && input.files[0];
    if (!file) return;
    if (file.size > 1024 * 1024) {
      showNotification("Files must be 1 MB or smaller", "error");
      input.value = "";
      return;
    }
    try {
      const response = await fetch("/api/upload", {
        method: "POST",
        headers: { "Content-Type": "application/json" },
        body: JSON.stringify({ filename: file.name, content: await file.text() }),
      });
      const data = await response.json();
      if (!response.ok || !data.success) {
        throw new Error(data.error || "Upload failed");
      }
      showNotification("File uploaded and indexed", "success");
      if (searchInput && searchInput.value.trim()) await performSearch();
      else showRecentSearches();
    } catch (error) {
      showNotification(error.message || "Upload failed", "error");
    } finally {
      input.value = "";
    }
  }

  async function showDaaLab() {
    const modal = document.getElementById("daaModal");
    const metrics = document.getElementById("daaMetrics");
    const query = searchInput ? searchInput.value.trim() : "";
    if (!modal || !metrics) return;
    modal.classList.add("show");
    modal.setAttribute("aria-hidden", "false");
    if (!query) {
      metrics.innerHTML = "<p>Enter a query and run a search to view its DAA metrics.</p>";
      return;
    }
    metrics.innerHTML = '<div class="daa-loading">Calculating algorithm metrics...</div>';
    try {
      const response = await fetch(`/api/daa-analytics?q=${encodeURIComponent(query)}`);
      const data = await response.json();
      if (!response.ok) throw new Error(data.error || "Unable to load analytics");
      renderDaaMetrics(data);
    } catch (error) {
      metrics.innerHTML = `<p class="daa-error">${escapeHtml(error.message || "Unable to load analytics")}</p>`;
    }
  }

  function renderDaaMetrics(data) {
    const metrics = document.getElementById("daaMetrics");
    if (!metrics) return;
    const huffman = data.huffman || {};
    const obst = data.obst || {};
    const clusters = data.clusterSplit || {};
    const lcs = data.lcs || [];
    const indexStats = data.index || {};
    const minhash = data.minhash || {};
    const suffix = data.suffix || {};
    const metricCard = (label, value, detail = "") => `
      <article class="daa-card">
        <span class="daa-card-label">${label}</span>
        <strong>${value}</strong>
        ${detail ? `<small>${detail}</small>` : ""}
      </article>`;
    const listText = (values) => (values && values.length ? values.join(", ") : "None");
    metrics.innerHTML = `
      <div class="daa-card-grid">
        ${metricCard("Quickselect top-20", `${data.quickselectMicros || 0} µs`, "Expected O(R), plus sorting 20 results")}
        ${metricCard("Full candidate sort", `${data.fullSortMicros || 0} µs`, "O(R log R) comparison baseline")}
        ${metricCard("BM25 ↔ TF-IDF inversions", data.bm25TfidfInversions || 0, "Merge-sort Kendall rank distance")}
        ${metricCard("Huffman compression", `${Number(huffman.ratio || 1).toFixed(2)}×`, `${huffman.rawBytes || 0} raw → ${huffman.compressedBytes || 0} encoded bytes`)}
        ${metricCard("Optimal BST", Number(obst.expectedSearchCost || 0).toFixed(3), `${obst.keys || 0} terms; "${escapeHtml(obst.lookupTerm || "")}" lookup: ${obst.lookupFound ? "found" : "not found"}`)}
        ${metricCard("Exact vertex cover", `${data.vertexCoverExactSize || 0} / approx ${data.vertexCoverApproxSize || 0}`, `exact/approx ratio ${Number(data.vertexCoverApproxRatio || 0).toFixed(3)}`)}
        ${metricCard("MinHash candidates", minhash.candidatePairs || 0, `${minhash.documents || 0} docs · 64 hashes · 16 bands`)}
        ${metricCard("Index build", `${Number(indexStats.buildMs || 0).toFixed(1)} ms`, `${indexStats.documents || 0} docs · ${indexStats.shards || 4} parallel shards`)}
        ${metricCard("Suffix index", suffix.built ? "Built" : "Lazy", `${suffix.textLength || 0} chars · ${Number(suffix.buildMs || 0).toFixed(1)} ms`)}
      </div>
      <section class="daa-section">
        <h3>Edmonds–Karp result partition</h3>
        <p>Min-cut capacity: ${Number(clusters.minCut || 0).toFixed(3)}</p>
        <p><strong>Cluster A:</strong> ${escapeHtml(listText(clusters.clusterA))}</p>
        <p><strong>Cluster B:</strong> ${escapeHtml(listText(clusters.clusterB))}</p>
        <p><strong>2-approx vertex cover (must-read):</strong> ${escapeHtml(listText(data.vertexCover))}</p>
        <p><strong>Exact branch-and-bound cover:</strong> ${escapeHtml(listText(data.exactVertexCover))}</p>
      </section>
      <section class="daa-section">
        <h3>Query-to-snippet LCS similarity</h3>
        ${lcs.length ? `<ul>${lcs.map((item) => `<li>${escapeHtml(item.filename || `Document ${item.docId}`)} — ${(Number(item.similarity || 0) * 100).toFixed(1)}%</li>`).join("")}</ul>` : "<p>No matching result snippets.</p>"}
      </section>
      <section class="daa-section">
        <h3>Kruskal document backbone</h3>
        <p>${(data.mst || []).length} MST/forest edges returned${(data.mst || []).length === 50 ? " (first 50 shown)" : ""}.</p>
      </section>
      <section class="daa-section">
        <h3>New retrieval modules</h3>
        <p>Available APIs: <code>/api/phrase-search</code>, <code>/api/near-search</code>, <code>/api/diverse-search</code>, <code>/api/matching-analysis</code>, <code>/api/query-expansion</code>, <code>/api/near-duplicates</code>, <code>/api/related-docs</code>, <code>/api/suffix-search</code>, <code>/api/extract-snippets</code>.</p>
      </section>`;
  }

  function closeDaaLab() {
    const modal = document.getElementById("daaModal");
    if (!modal) return;
    modal.classList.remove("show");
    modal.setAttribute("aria-hidden", "true");
  }

// Feeling Lucky search
async function feelingLucky() {
  const query = searchInput.value.trim();
  if (!query) return;
  showLoading();
  try {
    const response = await fetch("/api/search", {
      method: "POST",
      headers: { "Content-Type": "application/json" },
      body: JSON.stringify({ query: query }),
    });
    const data = await response.json();
    displayResults(data);
    if (isLoggedIn) addToSearchHistory(query);
  } catch (error) {
    console.error("Feeling Lucky error:", error);
    displayError("Failed to perform search. Please try again.");
  } finally {
    hideLoading();
  }
}

// ========== MAIN DISPLAY RESULTS FUNCTION (FIXED) ==========
function displayResults(data) {
  if (!resultsContainer || !resultsSection) return;
  resultsContainer.innerHTML = "";

  const correction = data.correction || "";
  const originalQuery = data.originalQuery || searchInput.value;
  const hasResults =
    data.hasResults === true || (data.results && data.results.length > 0);
  const quantum = data.quantum || {};
  const searchTimeMs = data.searchTimeMs || 0;

  // Show quantum badge if available
  if (quantum && quantum.groverIterations) {
    const badge = document.createElement("div");
    badge.className = "quantum-badge";
    badge.innerHTML = `
      <div class="quantum-badge-inner">
        <span class="quantum-icon">⚛️</span>
        <span class="quantum-label">Quantum-Ranked</span>
        <span class="quantum-detail">Grover: ${quantum.groverIterations} iterations · ${(quantum.groverProbability * 100).toFixed(1)}% confidence</span>
        <span class="quantum-time">🕐 ${searchTimeMs.toFixed(1)}ms</span>
        <button class="quantum-info-btn" onclick="showQuantumPanel('${escapeHtml(originalQuery)}')">Show Quantum Analysis ⚛️</button>
      </div>
    `;
    resultsContainer.appendChild(badge);
  }

  // CASE 1: No results but have spelling correction - Show "Did you mean?"
  if (
    !hasResults &&
    correction &&
    correction.trim() !== "" &&
    correction !== originalQuery
  ) {
    resultsSection.style.display = "block";
    resultsSection.scrollIntoView({ behavior: "smooth" });
    if (resultsCount)
      resultsCount.innerHTML = `No results found for "${escapeHtml(originalQuery)}"`;

    const didYouMeanDiv = document.createElement("div");
    didYouMeanDiv.className = "did-you-mean-container";
    didYouMeanDiv.innerHTML = `
      <div class="did-you-mean-box">
        <i class="fas fa-search"></i>
        <div class="did-you-mean-text">
          <span>Did you mean:</span>
          <button class="did-you-mean-link" onclick="searchWithCorrection('${escapeHtml(correction)}', '${escapeHtml(originalQuery)}')">
            ${escapeHtml(correction)}
          </button>
          <span>?</span>
        </div>
        <button class="search-instead-link" onclick="searchOriginalTerm('${escapeHtml(originalQuery)}')">
          Search instead for "${escapeHtml(originalQuery)}"
        </button>
      </div>
      <div class="no-results-message">
        <p>No results found for <strong>"${escapeHtml(originalQuery)}"</strong>.</p>
        <p>Try checking your spelling or click the suggestion above.</p>
      </div>
    `;
    resultsContainer.appendChild(didYouMeanDiv);
    return;
  }

  // CASE 2: No results and no correction
  if (!hasResults || !data.results || data.results.length === 0) {
    resultsSection.style.display = "block";
    if (resultsCount) resultsCount.textContent = "No results found";
    resultsContainer.innerHTML = `
      <div class="no-results">
        <i class="fas fa-search fa-3x"></i>
        <h3>No results found</h3>
        <p>Try different keywords or check your spelling</p>
      </div>
    `;
    return;
  }

  // CASE 3: We have results - Show them normally
  resultsSection.style.display = "block";
  resultsSection.scrollIntoView({ behavior: "smooth" });

  if (resultsCount) {
    resultsCount.innerHTML = `About <strong>${data.results.length}</strong> results 
      <span class="results-meta">(BM25 + TF-IDF + Cosine + Quantum Interference + PageRank)</span>`;
  }

  data.results.forEach((result) => {
    const resultItem = document.createElement("div");
    resultItem.className =
      "result-item" + (result.isGroverTop ? " grover-top" : "");

    const fileName = result.filename
      ? result.filename.split("/").pop()
      : "Unknown";
    const displayName =
      result.displayName || fileName.replace(".txt", "").replace(/_/g, " ");
    const snippet = result.snippet || "";
    const scores = result.scores || {};

    const scoreBar = scores.final
      ? `
      <div class="score-breakdown">
        <div class="score-bar-row"><span>BM25</span><div class="score-bar"><div style="width:${Math.min(scores.bm25 * 10, 100)}%"></div></div></div>
        <div class="score-bar-row"><span>TF-IDF</span><div class="score-bar"><div style="width:${Math.min(scores.tfidf * 100, 100)}%"></div></div></div>
        <div class="score-bar-row"><span>Cosine</span><div class="score-bar"><div style="width:${Math.min(scores.cosine * 100, 100)}%"></div></div></div>
        <div class="score-bar-row"><span>Quantum</span><div class="score-bar quantum-bar"><div style="width:${Math.min(scores.quantum * 200, 100)}%"></div></div></div>
        <div class="score-bar-row"><span>PageRank</span><div class="score-bar"><div style="width:${Math.min(scores.pagerank * 1000, 100)}%"></div></div></div>
      </div>`
      : "";

    resultItem.innerHTML = `
      ${result.isGroverTop ? '<div class="grover-top-badge">⚛️ Grover\'s Top Pick</div>' : ""}
      <div class="result-header">
        <div class="result-icon"><i class="fas fa-file-alt"></i></div>
        <a href="#" class="result-title" onclick="viewFullFile('${escapeHtml(result.filename)}', '${escapeHtml(originalQuery)}')">${escapeHtml(displayName)}</a>
        ${scores.final ? `<span class="relevance-score">${scores.final.toFixed(1)}</span>` : ""}
      </div>
      <div class="result-path">${escapeHtml(result.filename)}</div>
      ${snippet ? `<div class="result-snippet">${highlightSearchTerm(snippet, originalQuery)}</div>` : ""}
      <div class="result-occurrences">
        <span class="occurrence-count">${result.occurrences} relevance pts</span>
        <button class="extract-sentences-btn" onclick="extractSentences('${escapeHtml(result.filename)}', '${escapeHtml(originalQuery)}')" ${!isLoggedIn ? "disabled" : ""}>
          <i class="fas fa-paragraph"></i> Extract Sentences ${!isLoggedIn ? "(Login Required)" : ""}
        </button>
        <button class="concept-map-btn" onclick="showConceptMap('${escapeHtml(originalQuery)}')">🕸️ Concept Map</button>
        <button class="concept-map-btn" onclick="showRelatedDocs('${escapeHtml(result.filename)}')">🔗 Related</button>
      </div>
      ${scoreBar}
    `;
    resultsContainer.appendChild(resultItem);
  });
}

// ========== SPELLING CORRECTION FUNCTIONS ==========
async function searchWithCorrection(correctedTerm, originalTerm) {
  console.log("🔍 Searching with correction:", correctedTerm);
  if (searchInput) searchInput.value = correctedTerm;
  showLoading();
  try {
    const response = await fetch("/api/search", {
      method: "POST",
      headers: { "Content-Type": "application/json" },
      body: JSON.stringify({ query: correctedTerm }),
    });
    const data = await response.json();
    displayResults(data);
    if (isLoggedIn) addToSearchHistory(correctedTerm);
  } catch (error) {
    console.error("Search with correction error:", error);
    displayError("Failed to perform search. Please try again.");
  } finally {
    hideLoading();
  }
}

async function searchOriginalTerm(originalTerm) {
  console.log("🔍 Searching with original term:", originalTerm);
  if (searchInput) searchInput.value = originalTerm;
  showLoading();
  try {
    const response = await fetch("/api/search", {
      method: "POST",
      headers: { "Content-Type": "application/json" },
      body: JSON.stringify({ query: originalTerm }),
    });
    const data = await response.json();
    displayResults(data);
    if (isLoggedIn) addToSearchHistory(originalTerm);
  } catch (error) {
    console.error("Search error:", error);
    displayError("Failed to perform search. Please try again.");
  } finally {
    hideLoading();
  }
}

// ========== QUANTUM ANALYSIS PANEL ==========
async function showQuantumPanel(query) {
  try {
    const res = await fetch(
      `/api/quantum-analysis?q=${encodeURIComponent(query)}`,
    );
    const data = await res.json();
    const overlay = document.createElement("div");
    overlay.className = "quantum-panel-overlay";
    overlay.style.cssText = `position:fixed;top:0;left:0;width:100%;height:100%;background:rgba(0,0,0,0.7);display:flex;justify-content:center;align-items:center;z-index:20000;`;

    const grover = data.grover || {};
    const pq = data.postQuantum || {};
    const bloom = data.bloomFilter || {};
    const comp = data.compression || {};
    const idx = data.index || {};

    const ampHistory = grover.amplitudeHistory || [];
    const ampBars = ampHistory
      .map((v, i) => {
        const pct = Math.round(v * 100);
        return `<div style="display:flex;align-items:center;gap:8px;margin:3px 0">
        <span style="width:24px;font-size:11px;color:#aaa">i${i + 1}</span>
        <div style="background:linear-gradient(90deg,#8b5cf6,#06b6d4);height:16px;width:${Math.min(pct * 3, 300)}px;border-radius:3px;"></div>
        <span style="font-size:11px;color:#e2e8f0">${(v * 100).toFixed(2)}%</span>
      </div>`;
      })
      .join("");

    overlay.innerHTML = `
      <div style="background:#0f172a;color:#e2e8f0;border-radius:16px;width:90%;max-width:800px;max-height:85vh;overflow-y:auto;font-family:monospace;border:1px solid #334155;">
        <div style="padding:20px 24px;border-bottom:1px solid #334155;display:flex;justify-content:space-between;align-items:center;">
          <h2 style="margin:0;font-size:18px;">⚛️ Quantum Search Analysis: "${escapeHtml(query)}"</h2>
          <button onclick="this.closest('.quantum-panel-overlay').remove()" style="background:#ef4444;border:none;color:white;width:28px;height:28px;border-radius:50%;cursor:pointer;font-size:16px;">×</button>
        </div>
        <div style="padding:24px;display:grid;grid-template-columns:1fr 1fr;gap:16px;">
          <div style="background:#1e293b;border-radius:12px;padding:16px;grid-column:1/-1;">
            <h3 style="margin:0 0 12px;color:#8b5cf6;font-size:14px;">🔮 GROVER'S ALGORITHM (O(√N) Search)</h3>
            <div style="display:grid;grid-template-columns:repeat(3,1fr);gap:12px;margin-bottom:16px;">
              <div style="text-align:center;background:#0f172a;border-radius:8px;padding:12px;"><div style="font-size:24px;color:#8b5cf6;font-weight:bold;">${grover.iterations || 0}</div><div style="font-size:11px;color:#94a3b8;">Iterations</div></div>
              <div style="text-align:center;background:#0f172a;border-radius:8px;padding:12px;"><div style="font-size:24px;color:#06b6d4;font-weight:bold;">${((grover.probability || 0) * 100).toFixed(1)}%</div><div style="font-size:11px;color:#94a3b8;">Amplitude²</div></div>
              <div style="text-align:center;background:#0f172a;border-radius:8px;padding:12px;"><div style="font-size:24px;color:#10b981;font-weight:bold;">O(√${idx.documents || 0})</div><div style="font-size:11px;color:#94a3b8;">Speedup</div></div>
            </div>
            <div style="font-size:11px;color:#94a3b8;margin-bottom:12px;">${escapeHtml(grover.explanation || "")}</div>
            <div style="font-size:12px;color:#64748b;margin-bottom:8px;">Amplitude Evolution per Iteration:</div>
            ${ampBars || '<div style="color:#64748b;font-size:12px">No iterations recorded</div>'}
          </div>
          <div style="background:#1e293b;border-radius:12px;padding:16px;">
            <h3 style="margin:0 0 12px;color:#f59e0b;font-size:14px;">🔐 POST-QUANTUM CRYPTO</h3>
            <div style="font-size:12px;line-height:1.8;">
              <div><span style="color:#94a3b8;">Algorithm:</span> <span style="color:#fbbf24;">${pq.algorithm || "CRYSTALS-Kyber"}</span></div>
              <div><span style="color:#94a3b8;">Modulus q:</span> <span style="color:#e2e8f0;">${pq.modulus || 3329}</span></div>
              <div style="margin-top:8px;"><span style="color:#94a3b8;">ZKP Verified:</span> <span style="color:${pq.verified ? "#10b981" : "#ef4444"}">${pq.verified ? "✅ Valid" : "❌ Invalid"}</span></div>
            </div>
          </div>
          <div style="background:#1e293b;border-radius:12px;padding:16px;">
            <h3 style="margin:0 0 12px;color:#06b6d4;font-size:14px;">🌸 BLOOM FILTER</h3>
            <div style="font-size:12px;line-height:1.8;">
              <div><span style="color:#94a3b8;">Hash Functions:</span> <span style="color:#e2e8f0;">${bloom.hashFunctions || 7}</span></div>
              <div><span style="color:#94a3b8;">Vocabulary:</span> <span style="color:#e2e8f0;">${(bloom.vocabularySize || 0).toLocaleString()} terms</span></div>
              <div><span style="color:#94a3b8;">False Positive Rate:</span> <span style="color:#10b981;">${((bloom.falsePositiveRate || 0) * 100).toFixed(4)}%</span></div>
            </div>
          </div>
        </div>
        <div style="padding:16px 24px;border-top:1px solid #334155;font-size:11px;color:#475569;text-align:center;">🔬 Quantum simulation · Not a physical quantum computer</div>
      </div>
    `;
    document.body.appendChild(overlay);
    overlay.addEventListener("click", (e) => {
      if (e.target === overlay) overlay.remove();
    });
  } catch (err) {
    console.error("Quantum panel error:", err);
    showNotification("Quantum analysis unavailable", "error");
  }
}

// ========== CONCEPT MAP PANEL ==========
async function showConceptMap(query) {
  try {
    const res = await fetch(`/api/concept-map?q=${encodeURIComponent(query)}`);
    const data = await res.json();
    const concepts = data.concepts || {};
    if (Object.keys(concepts).length === 0) {
      showNotification("No concept map available for this query", "info");
      return;
    }
    const overlay = document.createElement("div");
    overlay.style.cssText = `position:fixed;top:0;left:0;width:100%;height:100%;background:rgba(0,0,0,0.6);display:flex;justify-content:center;align-items:center;z-index:20000;`;
    const conceptsHtml = Object.entries(concepts)
      .map(
        ([term, related]) => `
      <div style="background:#1e293b;border-radius:10px;padding:14px;border:1px solid #334155;">
        <div style="color:#8b5cf6;font-weight:bold;font-size:13px;margin-bottom:8px;">🔵 ${escapeHtml(term)}</div>
        <div style="display:flex;flex-wrap:wrap;gap:6px;">
          ${related.map((r) => `<span style="background:#0f172a;color:#06b6d4;padding:3px 8px;border-radius:20px;font-size:11px;cursor:pointer;" onclick="document.querySelector('#searchInput').value='${escapeHtml(r)}';this.closest('div[style]').remove();performSearch();">${escapeHtml(r)}</span>`).join("")}
        </div>
      </div>
    `,
      )
      .join("");
    overlay.innerHTML = `
      <div style="background:#0f172a;color:#e2e8f0;border-radius:16px;width:90%;max-width:700px;max-height:80vh;overflow-y:auto;font-family:system-ui;border:1px solid #334155;">
        <div style="padding:18px 24px;border-bottom:1px solid #334155;display:flex;justify-content:space-between;align-items:center;">
          <h2 style="margin:0;font-size:16px;">🕸️ Concept Map: "${escapeHtml(query)}"</h2>
          <button onclick="this.closest('div[style]').remove()" style="background:#ef4444;border:none;color:white;width:28px;height:28px;border-radius:50%;cursor:pointer;font-size:16px;">×</button>
        </div>
        <div style="padding:20px;display:grid;grid-template-columns:repeat(auto-fill,minmax(200px,1fr));gap:12px;">${conceptsHtml}</div>
        <div style="padding:12px 24px;color:#475569;font-size:11px;border-top:1px solid #1e293b;">Click any related term to search it</div>
      </div>
    `;
    document.body.appendChild(overlay);
    overlay.addEventListener("click", (e) => {
      if (e.target === overlay) overlay.remove();
    });
  } catch (err) {
    showNotification("Concept map unavailable", "info");
  }
}

// ========== RELATED DOCS (personalized PageRank + MinHash) ==========
async function showRelatedDocs(filename) {
  try {
    const res = await fetch(`/api/related-docs?doc=${encodeURIComponent(filename)}&limit=8`);
    const data = await res.json();
    const related = data.related || [];
    if (!related.length) {
      showNotification("No related documents found", "info");
      return;
    }
    const overlay = document.createElement("div");
    overlay.style.cssText = `position:fixed;top:0;left:0;width:100%;height:100%;background:rgba(0,0,0,0.6);display:flex;justify-content:center;align-items:center;z-index:20000;`;
    const rows = related.map((item) => `
      <div style="background:#1e293b;border-radius:10px;padding:12px;border:1px solid #334155;">
        <div style="color:#10b981;font-weight:bold;font-size:13px;margin-bottom:6px;">${escapeHtml(item.displayName || item.filename)}</div>
        <div style="font-size:11px;color:#94a3b8;line-height:1.6;">
          PPR ${(Number(item.personalizedPageRank || 0)).toExponential(3)} · Global ${(Number(item.globalPageRank || 0)).toExponential(3)}${item.minHashSimilarity !== undefined ? ` · MinHash ${Number(item.minHashSimilarity).toFixed(3)}` : ""}
        </div>
        <button onclick="viewFullFile('${escapeHtml(item.filename)}','');this.closest('div[style]').remove();" style="margin-top:8px;background:#0f172a;color:#06b6d4;border:1px solid #334155;border-radius:6px;padding:5px 10px;font-size:11px;cursor:pointer;">Open</button>
      </div>`).join("");
    overlay.innerHTML = `
      <div style="background:#0f172a;color:#e2e8f0;border-radius:16px;width:90%;max-width:720px;max-height:80vh;overflow-y:auto;font-family:system-ui;border:1px solid #334155;">
        <div style="padding:18px 24px;border-bottom:1px solid #334155;display:flex;justify-content:space-between;align-items:center;">
          <h2 style="margin:0;font-size:16px;">🔗 Related documents</h2>
          <button onclick="this.closest('div[style]').remove()" style="background:#ef4444;border:none;color:white;width:28px;height:28px;border-radius:50%;cursor:pointer;font-size:16px;">×</button>
        </div>
        <div style="padding:20px;display:grid;grid-template-columns:repeat(auto-fill,minmax(220px,1fr));gap:12px;">${rows}</div>
      </div>`;
    document.body.appendChild(overlay);
    overlay.addEventListener("click", (e) => { if (e.target === overlay) overlay.remove(); });
  } catch (err) {
    showNotification("Related documents unavailable", "info");
  }
}

// ========== EXTRACT SENTENCES ==========
async function extractSentences(filename, searchTerm) {
  if (!isLoggedIn) {
    showLoginModal();
    showNotification("Please login to extract sentences", "warning");
    return;
  }
  showLoading();
  try {
    const response = await fetch("/api/extract-sentences", {
      method: "POST",
      headers: { "Content-Type": "application/json" },
      body: JSON.stringify({ filename: filename, searchTerm: searchTerm }),
    });
    if (response.ok) {
      const sentences = await response.json();
      displaySentencesModal(filename, searchTerm, sentences);
    } else {
      throw new Error("Sentence extraction failed");
    }
  } catch (error) {
    console.error("Sentence extraction error:", error);
    showNotification("Failed to extract sentences: " + error.message, "error");
  } finally {
    hideLoading();
  }
}

function displaySentencesModal(filename, searchTerm, sentences) {
  const existingModal = document.querySelector(".sentences-modal-overlay");
  if (existingModal) existingModal.remove();
  const modalOverlay = document.createElement("div");
  modalOverlay.className = "sentences-modal-overlay";
  modalOverlay.style.cssText = `position:fixed;top:0;left:0;width:100%;height:100%;background:rgba(0,0,0,0.5);display:flex;justify-content:center;align-items:center;z-index:10000;`;
  const fileName = filename.split("/").pop() || filename;
  const displayName = fileName.replace(".txt", "").replace(/_/g, " ");
  let sentencesHtml = "";
  if (sentences && sentences.length > 0) {
    sentencesHtml = `<div style="background:#e8f0fe;padding:15px;border-radius:8px;margin-bottom:20px;"><strong>Found ${sentences.length} sentences containing "${searchTerm}"</strong></div><div style="max-height:400px;overflow-y:auto;">`;
    sentences.forEach((sentence, index) => {
      const sentenceText = sentence.sentence || sentence.text || sentence;
      const occurrences = sentence.occurrences || sentence.count || 1;
      sentencesHtml += `<div style="background:white;border:1px solid #e8eaed;border-radius:8px;padding:16px;margin-bottom:10px;">
        <div style="display:flex;justify-content:space-between;margin-bottom:8px;"><strong style="color:#1a73e8;">Sentence ${index + 1}</strong><span style="background:#34a853;color:white;padding:4px 8px;border-radius:12px;font-size:12px;">${occurrences} occurrence(s)</span></div>
        <div style="line-height:1.6;color:#3c4043;">${highlightSearchTerm(sentenceText, searchTerm)}</div>
      </div>`;
    });
    sentencesHtml += `</div>`;
  } else {
    sentencesHtml = `<div style="text-align:center;padding:40px;color:#5f6368;"><div style="font-size:48px;margin-bottom:16px;">🔍</div><h3>No Sentences Found</h3><p>No sentences found containing "${searchTerm}"</p></div>`;
  }
  modalOverlay.innerHTML = `
    <div style="background:white;border-radius:12px;width:90%;max-width:700px;max-height:80vh;display:flex;flex-direction:column;">
      <div style="padding:20px;border-bottom:1px solid #e8eaed;display:flex;justify-content:space-between;">
        <h3 style="margin:0;color:#1a73e8;">📝 Sentences from ${displayName}</h3>
        <button onclick="closeSentencesModal()" style="background:none;border:none;font-size:20px;cursor:pointer;">×</button>
      </div>
      <div style="padding:20px;flex:1;overflow-y:auto;">${sentencesHtml}</div>
      <div style="padding:20px;border-top:1px solid #e8eaed;display:flex;gap:10px;justify-content:flex-end;">
        <button onclick="closeSentencesModal()" style="padding:10px 20px;border:1px solid #dadce0;background:white;border-radius:4px;cursor:pointer;">Close</button>
        <button onclick="viewFullFile('${escapeHtml(filename)}', '${escapeHtml(searchTerm)}')" style="padding:10px 20px;background:#1a73e8;color:white;border:none;border-radius:4px;cursor:pointer;">View Full File</button>
      </div>
    </div>
  `;
  modalOverlay.addEventListener("click", (e) => {
    if (e.target === modalOverlay) closeSentencesModal();
  });
  document.body.appendChild(modalOverlay);
  document.body.style.overflow = "hidden";
}

function closeSentencesModal() {
  const modal = document.querySelector(".sentences-modal-overlay");
  if (modal) {
    modal.remove();
    document.body.style.overflow = "";
  }
}

// ========== VIEW FULL FILE ==========
async function viewFullFile(filename, searchTerm) {
  showLoading();
  try {
    let response = await fetch(filename);
    if (!response.ok)
      response = await fetch("Docs/" + filename.split("/").pop());
    if (!response.ok) throw new Error("File not found");
    const content = await response.text();
    displayFullFileModal(filename, searchTerm, content);
  } catch (error) {
    showNotification("Failed to load file content: " + error.message, "error");
  } finally {
    hideLoading();
  }
}

function displayFullFileModal(filename, searchTerm, content) {
  const existingModal = document.querySelector(".full-file-modal-overlay");
  if (existingModal) existingModal.remove();
  const modalOverlay = document.createElement("div");
  modalOverlay.className = "full-file-modal-overlay";
  modalOverlay.style.cssText = `position:fixed;top:0;left:0;width:100%;height:100%;background:rgba(0,0,0,0.5);display:flex;justify-content:center;align-items:center;z-index:10001;`;
  const fileName = filename.split("/").pop() || filename;
  const displayName = fileName.replace(".txt", "").replace(/_/g, " ");
  modalOverlay.innerHTML = `
    <div style="background:white;border-radius:12px;width:90%;max-width:900px;max-height:80vh;display:flex;flex-direction:column;">
      <div style="padding:20px;border-bottom:1px solid #e8eaed;display:flex;justify-content:space-between;">
        <h3 style="margin:0;color:#1a73e8;">📄 ${displayName}</h3>
        <button onclick="closeFullFileModal()" style="background:none;border:none;font-size:20px;cursor:pointer;">×</button>
      </div>
      <div style="padding:20px;border-bottom:1px solid #e8eaed;"><strong>Search term:</strong> "${searchTerm}"</div>
      <div style="padding:20px;flex:1;overflow-y:auto;background:#f8f9fa;"><div style="background:white;padding:20px;border-radius:8px;white-space:pre-wrap;font-family:monospace;">${highlightSearchTerm(content, searchTerm)}</div></div>
      <div style="padding:20px;border-top:1px solid #e8eaed;display:flex;gap:10px;justify-content:flex-end;">
        <button onclick="closeFullFileModal()" style="padding:10px 20px;border:1px solid #dadce0;background:white;border-radius:4px;cursor:pointer;">Close</button>
        <button onclick="downloadFile('${escapeHtml(filename)}', '${escapeHtml(displayName)}')" style="padding:10px 20px;background:#1a73e8;color:white;border:none;border-radius:4px;cursor:pointer;">Download</button>
      </div>
    </div>
  `;
  modalOverlay.addEventListener("click", (e) => {
    if (e.target === modalOverlay) closeFullFileModal();
  });
  document.body.appendChild(modalOverlay);
  document.body.style.overflow = "hidden";
}

function closeFullFileModal() {
  const modal = document.querySelector(".full-file-modal-overlay");
  if (modal) {
    modal.remove();
    document.body.style.overflow = "";
  }
}

function downloadFile(filename, displayName) {
  const link = document.createElement("a");
  link.href = filename;
  link.download = displayName + ".txt";
  document.body.appendChild(link);
  link.click();
  document.body.removeChild(link);
}

// ========== IMAGE SEARCH (OCR) ==========
function handleImageSearch() {
  const input = document.createElement("input");
  input.type = "file";
  input.accept = "image/*";
  input.onchange = (e) => {
    const file = e.target.files[0];
    if (file) processImageWithOCR(file);
  };
  input.click();
}

async function processImageWithOCR(file) {
  showNotification("Processing image with OCR...", "info");
  try {
    const {
      data: { text },
    } = await Tesseract.recognize(file, "eng");
    const cleanedText = text.trim().substring(0, 200);
    if (searchInput) searchInput.value = cleanedText;
    await performSearch();
  } catch (error) {
    showNotification("OCR failed: " + error.message, "error");
  }
}

// ========== VOICE SEARCH ==========
function handleVoiceSearch() {
  if (
    !("webkitSpeechRecognition" in window) &&
    !("SpeechRecognition" in window)
  ) {
    showNotification("Voice search not supported", "error");
    return;
  }
  const SpeechRecognition =
    window.SpeechRecognition || window.webkitSpeechRecognition;
  const recognition = new SpeechRecognition();
  recognition.continuous = false;
  recognition.interimResults = false;
  recognition.lang = "en-US";
  showNotification("Listening... Speak now", "info");
  recognition.start();
  recognition.onresult = (event) => {
    const transcript = event.results[0][0].transcript;
    if (searchInput) searchInput.value = transcript;
    performSearch();
    showNotification(`Voice search: "${transcript}"`, "success");
  };
  recognition.onerror = () => showNotification("Voice search failed", "error");
}

function resetToRegularSearch() {
  const imageResultsContainer = document.getElementById("imageSearchResults");
  const regularResultsContainer = document.getElementById("resultsContainer");
  if (imageResultsContainer) {
    imageResultsContainer.style.display = "none";
    imageResultsContainer.innerHTML = "";
  }
  if (regularResultsContainer) regularResultsContainer.style.display = "block";
  if (searchInput) searchInput.focus();
}

// ========== SEARCH HISTORY ==========
async function loadSearchHistory() {
  if (!isLoggedIn) return;
  try {
    const response = await fetch("/api/search-history");
    searchHistory = await response.json();
    updateSearchHistoryUI();
  } catch (error) {
    console.error(error);
  }
}

function updateSearchHistoryUI() {
  if (!historyItems) return;
  if (!isLoggedIn || searchHistory.length === 0) {
    historyItems.innerHTML =
      '<div class="no-history">No search history yet</div>';
    return;
  }
  historyItems.innerHTML = "";
  searchHistory.forEach((item) => {
    const historyItem = document.createElement("div");
    historyItem.className = "history-item";
    historyItem.innerHTML = `<span class="history-query">${escapeHtml(item.query)}</span><button class="history-remove" onclick="removeFromSearchHistory('${escapeHtml(item.query)}', event)"><i class="fas fa-times"></i></button>`;
    historyItem.addEventListener("click", (e) => {
      if (!e.target.closest(".history-remove")) {
        searchInput.value = item.query;
        performSearch();
        toggleSearchHistory();
      }
    });
    historyItems.appendChild(historyItem);
  });
}

async function addToSearchHistory(query) {
  if (!isLoggedIn) return;
  await loadSearchHistory();
}

async function removeFromSearchHistory(query, event) {
  if (event) event.stopPropagation();
  await loadSearchHistory();
}

async function clearSearchHistory() {
  if (!isLoggedIn) {
    showLoginModal();
    return;
  }
  try {
    await fetch("/api/clear-history", { method: "POST" });
    searchHistory = [];
    updateSearchHistoryUI();
    showNotification("Search history cleared", "success");
  } catch (error) {
    showNotification("Failed to clear history", "error");
  }
}

function toggleSearchHistory() {
  if (!isLoggedIn) {
    showLoginModal();
    return;
  }
  if (!searchHistorySection) return;
  const isVisible = searchHistorySection.style.display !== "none";
  searchHistorySection.style.display = isVisible ? "none" : "block";
  if (!isVisible) updateSearchHistoryUI();
}

// ========== USER AUTHENTICATION ==========
async function loginUser(email, password) {
  try {
    const response = await fetch("/api/login", {
      method: "POST",
      headers: { "Content-Type": "application/json" },
      body: JSON.stringify({ email, password }),
    });
    const result = await response.json();
    if (result.success) {
      isLoggedIn = true;
      await checkCurrentUser();
      hideAllModals();
      showNotification("Login successful!", "success");
      return true;
    } else {
      showNotification("Invalid email or password", "error");
      return false;
    }
  } catch (error) {
    showNotification("Login failed", "error");
    return false;
  }
}

async function registerUser(userData) {
  try {
    const response = await fetch("/api/register", {
      method: "POST",
      headers: { "Content-Type": "application/json" },
      body: JSON.stringify(userData),
    });
    const result = await response.json();
    if (result.success) {
      showNotification("Registration successful! Please login.", "success");
      switchToLoginTab();
      return true;
    } else {
      showNotification("Registration failed", "error");
      return false;
    }
  } catch (error) {
    showNotification("Registration failed", "error");
    return false;
  }
}

async function logoutUser() {
  await fetch("/api/logout", { method: "POST" });
  currentUser = null;
  isLoggedIn = false;
  searchHistory = [];
  updateUIForLoginState();
  hideAllModals();
  showNotification("Logged out successfully", "success");
}

// ========== MODAL MANAGEMENT ==========
function createModals() {
  const modalsContainer = document.createElement("div");
  modalsContainer.id = "modals-container";
  document.body.appendChild(modalsContainer);
}

function showLoginModal() {
  createAuthModal("login");
}
function showSignupModal() {
  createAuthModal("signup");
}

function createAuthModal(activeTab = "login") {
  document
    .querySelectorAll(".modal-overlay")
    .forEach((modal) => modal.remove());
  const modalOverlay = document.createElement("div");
  modalOverlay.className = "modal-overlay";
  modalOverlay.innerHTML = `
    <div class="modal-content login-modal">
      <div class="modal-header"><h3>${activeTab === "login" ? "Sign In" : "Create Account"}</h3><button class="modal-close" onclick="closeCurrentModal(this)"><i class="fas fa-times"></i></button></div>
      <div class="modal-body">
        <div class="login-tabs">
          <button class="tab-btn ${activeTab === "login" ? "active" : ""}" onclick="switchAuthTab('login')">Sign In</button>
          <button class="tab-btn ${activeTab === "signup" ? "active" : ""}" onclick="switchAuthTab('signup')">Sign Up</button>
        </div>
        <div class="tab-content ${activeTab === "login" ? "active" : ""}" id="login-tab">
          <form id="login-form" onsubmit="handleLogin(event)"><div class="form-group"><label>Email</label><input type="email" id="login-email" required></div><div class="form-group"><label>Password</label><input type="password" id="login-password" required></div><div class="modal-footer"><button type="button" class="btn-secondary" onclick="closeCurrentModal(this)">Cancel</button><button type="submit" class="btn-primary">Sign In</button></div></form>
        </div>
        <div class="tab-content ${activeTab === "signup" ? "active" : ""}" id="signup-tab">
          <form id="signup-form" onsubmit="handleSignup(event)"><div class="form-row"><div class="form-group"><label>First Name</label><input type="text" id="signup-firstname" required></div><div class="form-group"><label>Last Name</label><input type="text" id="signup-lastname" required></div></div><div class="form-group"><label>Email</label><input type="email" id="signup-email" required></div><div class="form-group"><label>Password</label><input type="password" id="signup-password" required minlength="6"></div><div class="form-group"><label>Confirm Password</label><input type="password" id="signup-confirm-password" required></div><div class="modal-footer"><button type="button" class="btn-secondary" onclick="closeCurrentModal(this)">Cancel</button><button type="submit" class="btn-primary">Create Account</button></div></form>
        </div>
      </div>
    </div>
  `;
  document.getElementById("modals-container").appendChild(modalOverlay);
}

function switchAuthTab(tab) {
  createAuthModal(tab);
}
function switchToLoginTab() {
  createAuthModal("login");
}

async function handleLogin(event) {
  event.preventDefault();
  const email = document.getElementById("login-email");
  const password = document.getElementById("login-password");
  if (email && password && (await loginUser(email.value, password.value)))
    hideAllModals();
}

async function handleSignup(event) {
  event.preventDefault();
  const firstName = document.getElementById("signup-firstname");
  const lastName = document.getElementById("signup-lastname");
  const email = document.getElementById("signup-email");
  const password = document.getElementById("signup-password");
  const confirmPassword = document.getElementById("signup-confirm-password");
  if (password.value !== confirmPassword.value) {
    showNotification("Passwords do not match", "error");
    return;
  }
  if (firstName && lastName && email && password) {
    await registerUser({
      firstName: firstName.value,
      lastName: lastName.value,
      email: email.value,
      password: password.value,
    });
  }
}

function closeCurrentModal(element) {
  const modal = element.closest(".modal-overlay");
  if (modal) modal.remove();
}

function hideAllModals() {
  document
    .querySelectorAll(".modal-overlay")
    .forEach((modal) => modal.remove());
}

// ========== UTILITY FUNCTIONS ==========
function showLoading() {
  if (loadingSpinner) loadingSpinner.style.display = "flex";
}
function hideLoading() {
  if (loadingSpinner) loadingSpinner.style.display = "none";
}

function escapeHtml(unsafe) {
  if (typeof unsafe !== "string") return unsafe;
  return unsafe
    .replace(/&/g, "&amp;")
    .replace(/</g, "&lt;")
    .replace(/>/g, "&gt;")
    .replace(/"/g, "&quot;")
    .replace(/'/g, "&#039;");
}

function highlightSearchTerm(text, searchTerm) {
  if (!searchTerm) return escapeHtml(text);
  const regex = new RegExp(`(${escapeRegex(searchTerm)})`, "gi");
  return escapeHtml(text).replace(
    regex,
    '<mark style="background:#fef7e0;padding:2px 4px;border-radius:3px;font-weight:600;color:#e37400;">$1</mark>',
  );
}

function escapeRegex(string) {
  return string.replace(/[.*+?^${}()|[\]\\]/g, "\\$&");
}

function displayError(message) {
  if (!resultsContainer) return;
  const imageResults = document.getElementById("imageSearchResults");
  if (imageResults) imageResults.style.display = "none";
  if (resultsSection) {
    resultsSection.style.display = "block";
    resultsSection.scrollIntoView({ behavior: "smooth", block: "start" });
  }
  if (resultsCount) resultsCount.textContent = "";
  resultsContainer.innerHTML = `<div class="no-results"><i class="fas fa-exclamation-triangle fa-3x"></i><h3>Search Error</h3><p>${escapeHtml(message)}</p></div>`;
}

function showNotification(message, type = "info") {
  document.querySelectorAll(".notification").forEach((n) => n.remove());
  const notification = document.createElement("div");
  notification.className = `notification notification-${type}`;
  notification.innerHTML = `<i class="fas fa-${type === "success" ? "check-circle" : type === "error" ? "exclamation-circle" : "info-circle"}"></i><span>${message}</span><button onclick="this.parentElement.remove()"><i class="fas fa-times"></i></button>`;
  notification.style.cssText = `position:fixed;top:20px;right:20px;background:${type === "success" ? "#34a853" : type === "error" ? "#ea4335" : "#4285f4"};color:white;padding:12px 16px;border-radius:8px;box-shadow:0 4px 12px rgba(0,0,0,0.15);display:flex;align-items:center;gap:10px;z-index:10001;max-width:400px;`;
  document.body.appendChild(notification);
  setTimeout(() => notification.remove(), 5000);
}
