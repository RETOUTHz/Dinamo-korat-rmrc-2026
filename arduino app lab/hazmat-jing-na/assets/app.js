const canvas1 = document.getElementById("videoCanvas1");
const ctx1 = canvas1.getContext("2d");

const canvas2 = document.getElementById("videoCanvas2");
const ctx2 = canvas2.getContext("2d");

const socket = io();

let busy1 = false;
let busy2 = false;

canvas1.width = 1280;
canvas1.height = 720;

canvas2.width = 1280;
canvas2.height = 720;

socket.on("connect", () => {
    console.log("CONNECTED");
});

// กล้อง 1
socket.on("frame1", (data) => {
    if (busy1) return;
    busy1 = true;

    const img = new Image();
    img.src = "data:image/jpeg;base64," + data;

    img.onload = () => {
        ctx1.clearRect(0, 0, canvas1.width, canvas1.height);
        ctx1.drawImage(img, 0, 0, canvas1.width, canvas1.height);
        busy1 = false;
    };

    img.onerror = () => {
        busy1 = false;
    };
});

// กล้อง 2
socket.on("frame2", (data) => {
    if (busy2) return;
    busy2 = true;

    const img = new Image();
    img.src = "data:image/jpeg;base64," + data;

    img.onload = () => {
        ctx2.clearRect(0, 0, canvas2.width, canvas2.height);
        ctx2.drawImage(img, 0, 0, canvas2.width, canvas2.height);
        busy2 = false;
    };

    img.onerror = () => {
        busy2 = false;
    };
});