function updateUsage(type, percentage) {
    const circle = document.getElementById(`${type}-circle`);
    const value = document.getElementById(`${type}-value`);

    circle.style.setProperty("--progress", `${percentage}%`);
    value.textContent = `${percentage}%`;
}
updateUsage("cpu", 65);
updateUsage("ram", 42);