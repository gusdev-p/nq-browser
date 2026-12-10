const searchBar = document.getElementById("search-bar");
const searchButton = document.getElementById("search-button");
const versionTitle = document.getElementById("version");

document.addEventListener("DOMContentLoaded", () => {
    setTimeout(async () => {
        searchBar.focus();
        const version = await nq.browser.getVersion();
        versionTitle.innerText += ` | v${version}`;
    }, 100);
});

searchButton.addEventListener("click", () => { search() });
document.addEventListener("keydown", (e) => {
    if (e.key.toLowerCase() === "enter") {
        search();
    }
});

const search = async() => {
    if (searchBar.value === "") return;

    const toSearch = searchBar.value;
    console.log("to search:",toSearch);
    const url = `https://www.google.com/search?q=${encodeURIComponent(toSearch)}`;
    window.location.href = url;
}
