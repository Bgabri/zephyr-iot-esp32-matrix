class api {
    static displayUrl = 'http://192.168.4.1/display';


    static async getDisplay() {
        const res = await fetch(this.displayUrl);
        if (!res.ok) throw new Error('Failed to fetch display: ' + res.status);
        const info = await res.json();
        return info;
    }

    static async setBrightness(brightness) {
        fetch(`${this.displayUrl}`, {
            method: 'PUT',
            headers: { 'Content-Type': 'application/json' },
            body: JSON.stringify({ brightness: brightness })
        });
    }

    static async toggleBlank(blank) {
        if (blank) {
            fetch(`${this.displayUrl}/blank`, { method: 'PUT' });
        }
        else {
            fetch(`${this.displayUrl}/unblank`, { method: 'PUT' });
        }
    }

    static async reset() {
        return fetch(`${this.displayUrl}/reset`, { method: 'PUT' });
    }


    static async setPixel(x, y, color) {
        fetch(`${this.displayUrl}/pixel?x=${x}&y=${y}`, {
            method: 'PUT',
            headers: { 'Content-Type': 'application/json' },
            body: JSON.stringify(color)
        });
    }

    static async getPixel(x, y) {
        const response = await fetch(`${this.displayUrl}/pixel?x=${x}&y=${y}`);
        return response.json();
    }

}

function hexToRgb(hex) {
    const bigint = parseInt(hex.slice(1), 16);
    const r = (bigint >> 16) & 255;
    const g = (bigint >> 8) & 255;
    const b = bigint & 255;
    return { r: r, g: g, b: b };
}
function intToRgb(n) {
    const r = n & 0xFF;
    const g = (n >> 8) & 0xFF;
    const b = (n >> 16) & 0xFF;
    console.log(n, r, g, b);
    return { r: r, g: g, b: b };

}

const colorPicker = document.getElementById('color-picker');
const brightnessInput = document.getElementById('brightness-range');
const toggleButton = document.getElementById('blank-toggle');
const resetButton = document.getElementById('reset-button');
const matrixElement = document.getElementById('matrix');
const statusElement = document.getElementById('status');

let brightnessDebounceTimer = null;
const BRIGHTNESS_DEBOUNCE_MS = 150;

function setStatus(msg) {
    statusElement.textContent = msg || '';
    setTimeout(() => { statusElement.textContent = '' }, 2500);
}

function onBrightnessChange(event) {
    const brightness = parseInt(event.target.value);

    if (brightnessDebounceTimer) clearTimeout(brightnessDebounceTimer);
    brightnessDebounceTimer = setTimeout(() => {
        api.setBrightness(brightness);
        brightnessDebounceTimer = null;
    }, BRIGHTNESS_DEBOUNCE_MS);
}


function updateCell(cell, color) {
    const x = parseInt(cell.dataset.x);
    const y = parseInt(cell.dataset.y);
    var css = `rgb(${color.r}, ${color.g}, ${color.b})`;
    if (cell.style.background === css) return;
    api.setPixel(x, y, color);
    cell.style.background = css;
}

function onCellClick(event) {
    const cell = event.target;
    const color = hexToRgb(colorPicker.value);
    updateCell(cell, color);
}

function onCellRightClick(event) {
    event.preventDefault();
    const cell = event.target;
    const color = { r: 0, g: 0, b: 0 };
    updateCell(cell, color);
}

function createGrid(div, width, height) {
    div.innerHTML = '';
    for (let y = 0; y < height; y++) {
        for (let x = 0; x < width; x++) {
            const cell = document.createElement('div');
            cell.className = 'cell';
            cell.dataset.x = x;
            cell.dataset.y = y;
            cell.style.background = '#000';
            cell.addEventListener('click', onCellClick);
            cell.addEventListener('mouseover', (event) => {
                if (event.buttons === 1) {
                    onCellClick(event);
                } else if (event.buttons === 2) {
                    onCellRightClick(event);
                }
            });
            cell.addEventListener('contextmenu', onCellRightClick);
            div.appendChild(cell);
        }
    }
    div.addEventListener('contextmenu', (event) => {
        event.preventDefault();
    });
    div.addEventListener('click', (event) => {
        event.preventDefault();
    });
}

function onReset() {
    api.reset();
    setup();
}

function onToggle(event) {
    const blank = !event.target.checked;
    api.toggleBlank(blank);
}

toggleButton.addEventListener('change', onToggle);
resetButton.addEventListener('click', onReset);
brightnessInput.addEventListener('input', onBrightnessChange);
setStatus('Ready');

async function setup() {
    var info = await api.getDisplay();
    createGrid(matrixElement, info.w, info.h)
    for (const cell of matrixElement.children) {
        if (cell.className !== 'cell') continue;
        let x = parseInt(cell.dataset.x);
        let y = parseInt(cell.dataset.y);
        let color = intToRgb(info.buffer[info.w * y + x]);
        cell.style.background = `rgb(${color.r}, ${color.g}, ${color.b})`;
    }
    toggleButton.checked = !info.blank;
    brightnessInput.value = info.brightness;
}

setup();