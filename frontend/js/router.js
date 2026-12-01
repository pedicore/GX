const dataBtn = document.querySelectorAll("[data-page]");
async function loadPage(page) {
  const response = await fetch(`./${page}.html`);
  if (page === "dashboard") {
    window.location.href = "./index.html";
    return;
  }
  if (!response.ok) {
    console.error("Page not found:", page);
    return;
  }

  const html = await response.text();

  document.getElementById("page-content").innerHTML = html;
}
dataBtn.forEach((button) => {
  button.addEventListener("click", () => {
    loadPage(button.dataset.page);
  });
});
