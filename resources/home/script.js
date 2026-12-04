const searchBar = document.getElementById("search-bar");
const searchButton = document.getElementById("search-button");

document.addEventListener("DOMContentLoaded", () => {
    setTimeout(() => {
        searchBar.focus();
    }, 100);
});

searchButton.addEventListener("click", () => { search() });
document.addEventListener("keydown", (e) => {
    if (e.key.toLowerCase() === "enter") {
        search();
    }
});

const search = () => {
    const toSearch = searchBar.value;
    console.log("to search:",toSearch);
    const url = `https://www.google.com/search?q=${encodeURIComponent(toSearch)}`;
    window.location.href = url;
}