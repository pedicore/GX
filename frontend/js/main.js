const toggleButton = document.getElementById("sidebar-toggle");
const appLayout = document.querySelector(".app-layout");
document.documentElement.classList.remove("loading");

toggleButton.addEventListener("click", (e) => {
  e.preventDefault();
  appLayout.classList.toggle("collapsed");
});
//============
// Files activity
//============
const activityBtn = document.getElementById("activityBtn");
const activityList = document.getElementById("activityList");
const arrow = document.getElementById("arrow");

activityBtn.addEventListener("click", () => {
  const expanded = activityList.classList.toggle("expanded");

  if (expanded) {
    activityList.style.maxHeight = activityList.scrollHeight + "px";
  } else {
    activityList.style.maxHeight = "146px";
  }

  arrow.classList.toggle("rotated", expanded);
  activityBtn.setAttribute("aria-expanded", String(expanded));
});

