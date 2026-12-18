(() => {
  "use strict";
  document.querySelectorAll("[data-compare]").forEach((photo) => {
    const divider = photo.querySelector(".photo-divider");
    let value = 50;
    const set = (next) => {
      value = Math.max(0, Math.min(100, next));
      photo.style.setProperty("--split", value + "%");
      divider.setAttribute("aria-valuenow", String(Math.round(value)));
      divider.setAttribute(
        "aria-valuetext",
        `${Math.round(value)}% original photograph`,
      );
    };
    const move = (event) => {
      const rect = photo.getBoundingClientRect();
      set(((event.clientX - rect.left) / rect.width) * 100);
    };
    divider.addEventListener("pointerdown", (event) => {
      event.preventDefault();
      divider.focus({ preventScroll: true });
      divider.setPointerCapture(event.pointerId);
      move(event);
    });
    divider.addEventListener("pointermove", (event) => {
      if (divider.hasPointerCapture(event.pointerId)) move(event);
    });
    divider.addEventListener("pointerup", (event) => {
      if (divider.hasPointerCapture(event.pointerId))
        divider.releasePointerCapture(event.pointerId);
    });
    divider.addEventListener("keydown", (event) => {
      const steps = {
        ArrowLeft: -1,
        ArrowDown: -1,
        ArrowRight: 1,
        ArrowUp: 1,
        PageDown: -10,
        PageUp: 10,
      };
      if (event.key in steps)
        set(value + steps[event.key] * (event.shiftKey ? 10 : 1));
      else if (event.key === "Home") set(0);
      else if (event.key === "End") set(100);
      else return;
      event.preventDefault();
    });
    set(value);
    if (!photo.hasAttribute("data-auto")) return;
    // sweeps on its own while on screen, until someone takes the handle
    const reduced = matchMedia("(prefers-reduced-motion: reduce)");
    let auto = true,
      visible = false,
      raf = 0,
      last = 0,
      phase = 0;
    const tick = (now) => {
      raf = 0;
      if (!auto || !visible || reduced.matches) return;
      if (last) phase += (now - last) / 1000;
      last = now;
      set(50 + 30 * Math.sin((phase * 2 * Math.PI) / 7));
      raf = requestAnimationFrame(tick);
    };
    const stop = () => (auto = false);
    divider.addEventListener("pointerdown", stop);
    divider.addEventListener("keydown", stop);
    new IntersectionObserver(
      ([entry]) => {
        visible = entry.isIntersecting;
        last = 0;
        if (visible && !raf) raf = requestAnimationFrame(tick);
      },
      { threshold: 0.4 },
    ).observe(photo);
  });
})();
