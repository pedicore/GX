//============
// CPU Chart
//============

const ctx = document.getElementById("cpu-chart");
const rchartt = document.getElementById("ram-chart");

const cpuChart = new Chart(ctx, {
  type: "line",

  data: {
    labels: ["0s", "1s", "2s", "3s", "4s"],
    datasets: [
      {
        label: "CPU Usage",
        data: [100, 30, 25, 60, 40],
        borderColor: "#38bdf8",
        backgroundColor: "rgba(56, 189, 248, 0.15)",
        tension: 0,
        fill: true,
        pointRadius: 3,
      },
    ],
  },

  options: {
    responsive: true,
    maintainAspectRatio: false,
    animation: false,
    scales: {
      y: {
        min: 0,
        max: 100,
        
        ticks: {
          stepSize: 100
        }
      },
    },
    plugins: {
      legend: {
        display: false,
        labels: {
          boxWidth: 0,
          boxHeight: 0,
        },
      },
    },
  },
});

//============
// RAM Chart
//============

const ramchart = new Chart(rchartt, {
  type: "line",

  data: {
    labels: ["0s", "1s", "2s", "3s", "4s"],
    datasets: [
      {
        label: "RAM Usage",
        data: [100, 30, 25, 60, 40],
        borderColor: "#38bdf8",
        backgroundColor: "rgba(56, 189, 248, 0.15)",
        tension: 0,
        fill: true,
        pointRadius: 3,
      },
    ],
  },

  options: {
    responsive: true,
    maintainAspectRatio: false,
    animation: false,
    scales: {
      y: {
        min: 0,
        max: 100,
        ticks: {
          stepSize: 100 
        }
      },
    },
    plugins: {
      legend: {
        display: false,
        labels: {
          boxWidth: 0,
          boxHeight: 0,
        },
      },
    },
  },
});

//============
// Live CPU Data
//============

setInterval(() => {
  const newCpuValue = Math.floor(Math.random() * 101);
  const newRamValue = Math.floor(Math.random() * 101);

  const values = cpuChart.data.datasets[0].data;
  const labels = cpuChart.data.labels;

  const valuesRam = ramchart.data.datasets[0].data;
  const labelsRam = ramchart.data.labels;

  valuesRam.push(newRamValue);
  labelsRam.push(new Date().toLocaleTimeString());

  values.push(newCpuValue);
  labels.push(new Date().toLocaleTimeString());

  if (values.length > 5) {
    values.shift();
    labels.shift();
  }
  if (valuesRam.length > 5) {
    valuesRam.shift();
    labelsRam.shift();
  }

  cpuChart.update("none");
  ramchart.update("none");
}, 1000);

//===============
// Change display
//===============

const chartBtn = document.querySelectorAll(".chart-btn");

const chartContainers = document.querySelectorAll(".chart-area[data-chart]");



chartBtn.forEach((button) => {
  button.addEventListener("click", () => {
    const selectedChart = button.dataset.chart;

    console.log(selectedChart);

    chartContainers.forEach((chart) => {
      if (selectedChart === "all" || chart.dataset.chart === selectedChart) {
        chart.style.display = "";
      } else {
        chart.style.display = "none";

      }
    });
  });
});
