const canvas = document.getElementById('canvas');
const player = document.getElementById('player');
const stage = document.getElementById('stage');
const start = document.getElementById('start');
const status = document.getElementById('status');
const held = new Map();
let running = false;

function input(action, down = 1) {
    if (running && Module._phase_input) Module._phase_input(action, down);
}

function releaseAll() {
    held.clear();
    input(5);
}

function fit() {
    const fullscreen = document.fullscreenElement === player;
    const availableWidth = fullscreen ? stage.clientWidth : document.querySelector('main').clientWidth - 32;
    const toolbarHeight = player.querySelector('.toolbar').getBoundingClientRect().height;
    const availableHeight = fullscreen ? stage.clientHeight :
        Math.max(100, innerHeight - stage.getBoundingClientRect().top - toolbarHeight - 22);
    let scale = Math.max(0.1, Math.min(availableWidth / 320, availableHeight / 200));
    if (!fullscreen && scale >= 1) scale = Math.min(4, Math.floor(scale));
    canvas.style.width = 320 * scale + 'px';
    canvas.style.height = 200 * scale + 'px';
    player.style.setProperty('--game-width', 320 * scale + 'px');
}

async function fullscreen() {
    try {
        if (document.fullscreenElement) await document.exitFullscreen();
        else await player.requestFullscreen();
    } catch {
        status.textContent = 'Pełny ekran jest niedostępny. Gra działa w oknie.';
    }
    canvas.focus({preventScroll: true});
    fit();
}

document.getElementById('fullscreen').onclick = fullscreen;
new ResizeObserver(fit).observe(stage);
window.addEventListener('resize', fit);
document.addEventListener('fullscreenchange', fit);
window.addEventListener('blur', releaseAll);
document.addEventListener('visibilitychange', () => { if (document.hidden) releaseAll(); });

for (const button of document.querySelectorAll('[data-held]')) {
    button.addEventListener('pointerdown', event => {
        if (!running || event.button !== 0) return;
        event.preventDefault();
        button.setPointerCapture(event.pointerId);
        const action = Number(button.dataset.held);
        held.set(event.pointerId, action);
        canvas.focus({preventScroll: true});
        input(action);
    });
    for (const type of ['pointerup', 'pointercancel', 'lostpointercapture']) {
        button.addEventListener(type, event => {
            const action = held.get(event.pointerId);
            if (action === undefined) return;
            held.delete(event.pointerId);
            if (![...held.values()].includes(action)) input(action, 0);
        });
    }
}
for (const button of document.querySelectorAll('[data-action]')) {
    button.onclick = () => {
        canvas.focus({preventScroll: true});
        input(Number(button.dataset.action));
    };
}
canvas.addEventListener('pointerdown', () => canvas.focus({preventScroll: true}));
window.addEventListener('keydown', event => {
    if (!running || document.activeElement !== canvas) return;
    if (event.code !== 'KeyN' && event.code !== 'KeyM') return;
    // Some browsers reserve Ctrl+N before dispatching it to the page.
    if (event.altKey || event.metaKey || event.ctrlKey === event.shiftKey) return;
    event.preventDefault();
    event.stopImmediatePropagation();
    if (!event.repeat) {
        held.clear();
        input(event.code === 'KeyN' ? 6 : 7);
    }
}, {capture: true});
canvas.addEventListener('keydown', event => {
    if (['Tab', 'F1', 'F2', 'F3', 'F4', 'F11', 'ArrowLeft', 'ArrowRight', 'ArrowUp', 'ArrowDown', ' '].includes(event.key)) event.preventDefault();
    if (event.key === 'F11' && !event.repeat) fullscreen();
});

var Module = {
    canvas, noInitialRun: true,
    onRuntimeInitialized() {
        start.disabled = false;
        status.textContent = '';
        fit();
    },
    onAbort() { status.textContent = 'Nie udało się uruchomić gry.'; }
};
start.onclick = () => {
    if (running) return;
    running = true;
    start.hidden = true;
    document.body.classList.add('playing');
    canvas.focus({preventScroll: true});
    Module.callMain([]);
    fit();
};
fit();
