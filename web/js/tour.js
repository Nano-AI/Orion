(() => {
  "use strict";
  // One recording with chapters: it plays through while on screen; picking a
  // chapter plays that step and holds on its last frame.
  const root = document.querySelector("[data-tour]");
  if (!root) return;
  const video = root.querySelector("video"),
    toggle = root.querySelector(".tour-toggle"),
    buttons = [...root.querySelectorAll("[data-at]")],
    starts = buttons.map((b) => Number(b.dataset.at)),
    reduced = matchMedia("(prefers-reduced-motion: reduce)");
  let holdAt = null, // stop here: the end of the chapter someone picked
    parked = false, // paused on purpose, so scrolling back does not restart it
    raf = 0;
  const load = () => {
    if (!video.src) video.src = video.dataset.src;
  };
  const seek = (time) => {
    if (video.readyState >= 1) video.currentTime = time;
    else
      video.addEventListener("loadedmetadata", () => (video.currentTime = time), {
        once: true,
      });
  };
  const list = root.querySelector(".tour-chapters");
  let shown = -1;
  const paint = () => {
    const now = video.currentTime,
      total = video.duration || 30.47;
    let current = 0;
    starts.forEach((start, k) => {
      if (now >= start - 0.05) current = k;
    });
    buttons.forEach((button, k) => {
      const end = starts[k + 1] ?? total,
        fill = k < current ? 1 : k > current ? 0 : (now - starts[k]) / (end - starts[k]);
      button.style.setProperty("--fill", String(Math.max(0, Math.min(1, fill))));
      if (k === current) button.setAttribute("aria-current", "step");
      else button.removeAttribute("aria-current");
    });
    if (current !== shown) {
      // on a phone the chapters are one scrolling row: keep the current one in it
      shown = current;
      const b = buttons[current];
      list.scrollTo({
        left: b.offsetLeft - (list.clientWidth - b.offsetWidth) / 2,
        behavior: reduced.matches ? "auto" : "smooth",
      });
    }
    if (holdAt !== null && now >= holdAt) {
      holdAt = null;
      parked = true;
      video.pause();
    }
  };
  const loop = () => {
    paint();
    raf = video.paused ? 0 : requestAnimationFrame(loop);
  };
  const sync = () => {
    root.dataset.playing = String(!video.paused);
    toggle.setAttribute("aria-label", video.paused ? "Play" : "Pause");
    if (!video.paused && !raf) raf = requestAnimationFrame(loop);
  };
  video.addEventListener("play", sync);
  video.addEventListener("pause", sync);
  video.addEventListener("seeked", paint);
  buttons.forEach((button, k) =>
    button.addEventListener("click", () => {
      load();
      seek(starts[k] + 0.01);
      holdAt = (starts[k + 1] ?? Infinity) - 0.1;
      parked = false;
      video.play().catch(() => {});
    }),
  );
  toggle.addEventListener("click", () => {
    if (video.paused) {
      holdAt = null;
      parked = false;
      load();
      video.play().catch(() => {});
    } else {
      parked = true;
      video.pause();
    }
  });
  new IntersectionObserver(
    ([entry]) => {
      if (entry.isIntersecting && !parked && !reduced.matches) {
        load();
        video.play().catch(() => {});
      } else if (!entry.isIntersecting && !video.paused) video.pause();
    },
    { threshold: 0.5 },
  ).observe(root);
  sync();
  paint();
})();
