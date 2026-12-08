// CSS pixels throughout. Windowed games leave breathing room around the player.
function gameViewport(baseWidth, baseHeight, availableWidth, availableHeight, fullscreen, native = false) {
  const fit = Math.max(0, Math.min(availableWidth / baseWidth, availableHeight / baseHeight));
  const scale = fullscreen || fit < 1 ? fit : Math.floor(fit);
  return native ? {width: availableWidth, height: availableHeight, scale: 1}
                : {width: baseWidth * scale, height: baseHeight * scale, scale};
}

function fitGameCanvas(baseWidth, baseHeight, native = false) {
  const player = document.getElementById('player');
  const canvas = document.getElementById('canvas');
  const main = document.querySelector('main');
  const full = (document.fullscreenElement || document.webkitFullscreenElement) === player;
  const style = getComputedStyle(main);
  const width = full ? player.clientWidth : Math.min(Math.max(baseWidth, innerWidth * .8),
    main.clientWidth - parseFloat(style.paddingLeft) - parseFloat(style.paddingRight) - 2);
  // Use document position so scrolling cannot change the selected integer scale.
  const top = player.getBoundingClientRect().top + scrollY;
  const height = full ? player.clientHeight : Math.min(Math.max(baseHeight, innerHeight * .8), innerHeight - top - 18);
  const view = gameViewport(baseWidth, baseHeight, Math.max(1, width), Math.max(1, height), full, native);
  canvas.style.width = view.width + 'px';
  canvas.style.height = view.height + 'px';
  if (!full) player.style.setProperty('--game-width', view.width + 'px');
  return view;
}
