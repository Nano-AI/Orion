(() => {
  "use strict";
  const reduced = matchMedia("(prefers-reduced-motion: reduce)");
  const nav = document.querySelector(".nav"),
    menu = document.querySelector(".nav__toggle");
  const closeMenu = () => {
    nav.classList.remove("is-open");
    menu.setAttribute("aria-expanded", "false");
  };
  menu.addEventListener("click", () => {
    const open = nav.classList.toggle("is-open");
    menu.setAttribute("aria-expanded", String(open));
  });
  nav
    .querySelectorAll("a")
    .forEach((a) => a.addEventListener("click", closeMenu));
  nav.addEventListener("keydown", (e) => {
    if (e.key === "Escape") {
      closeMenu();
      menu.focus();
    }
  });
  document.addEventListener("pointerdown", (e) => {
    if (!nav.contains(e.target)) closeMenu();
  });
  const opening = document.querySelector(".opening"),
    developed = document.querySelector(".opening__developed");
  let held = false,
    scheduled = false;
  const paint = () => {
    scheduled = false;
    developed.style.opacity = held ? 0 : 1;
  };
  addEventListener(
    "scroll",
    () => {
      if (!scheduled) {
        scheduled = true;
        requestAnimationFrame(paint);
      }
    },
    { passive: true },
  );
  reduced.addEventListener("change", paint);
  const compare = document.querySelector("#hero-compare");
  const setHeld = (v) => {
    held = v;
    compare.setAttribute("aria-pressed", String(v));
    compare.querySelector("span").textContent = v
      ? "Original, as shot"
      : "Hold to see original";
    paint();
  };
  compare.addEventListener("pointerdown", (e) => {
    compare.setPointerCapture(e.pointerId);
    setHeld(true);
  });
  ["pointerup", "pointercancel", "lostpointercapture", "blur"].forEach((evt) =>
    compare.addEventListener(evt, () => setHeld(false)),
  );
  compare.addEventListener("keydown", (e) => {
    if (e.key === " " || e.key === "Enter") {
      e.preventDefault();
      setHeld(true);
    }
  });
  compare.addEventListener("keyup", (e) => {
    if (e.key === " " || e.key === "Enter") setHeld(false);
  });
  const input = document.querySelector("#exposure"),
    frames = [...document.querySelectorAll(".exposure-frames > img")],
    output = document.querySelector("#ev");
  const expose = () => {
    const value = Number(input.value),
      base = Math.min(5, Math.floor(value)),
      blend = value - base;
    frames.forEach(
      (f, i) => (f.style.opacity = i <= base ? 1 : i === base + 1 ? blend : 0),
    );
    const ev = (value - 3) / 2;
    output.value = ev.toFixed(2);
    input.setAttribute("aria-valuetext", ev.toFixed(2) + " EV");
  };
  input.addEventListener("input", () => {
    expose();
    document.querySelector("#ev-error").hidden = true;
    output.removeAttribute("aria-invalid");
  });
  output.addEventListener("input", () => {
    const valid = output.value !== "" && output.validity.valid;
    output.setAttribute("aria-invalid", String(!valid));
    document.querySelector("#ev-error").hidden = valid;
    if (!valid) return;
    input.value = Number(output.value) * 2 + 3;
    const saved = output.value;
    expose();
    output.value = saved;
  });
  document.querySelector("#exposure-reset").addEventListener("click", () => {
    input.value = 3;
    expose();
    output.removeAttribute("aria-invalid");
    document.querySelector("#ev-error").hidden = true;
  });
  const controls = [
    ...document.querySelectorAll(".control-tray input,.control-tray button"),
  ];
  controls.forEach((control) => (control.disabled = true));
  const loadExposure = () => {
    frames.forEach((frame) => (frame.loading = "eager"));
    Promise.all(frames.map((frame) => frame.decode()))
      .then(() => {
        ready = true;
        controls.forEach((control) => (control.disabled = false));
        document.querySelector("#capture-status").hidden = true;
        document
          .querySelector(".control-tray")
          .setAttribute("aria-busy", "false");
      })
      .catch(() => {
        document.querySelector("#capture-status").textContent =
          "The preview could not load. Reload the page to try again.";
        document
          .querySelector(".control-tray")
          .setAttribute("aria-busy", "false");
      });
  };
  // the Exposure slider drifts on its own while on screen, until someone touches it
  let ready = false,
    autoExposure = true,
    trayVisible = false,
    exposureRaf = 0,
    exposureLast = 0,
    exposurePhase = 0;
  const drift = (now) => {
    exposureRaf = 0;
    if (!autoExposure || !trayVisible || reduced.matches) return;
    if (ready) {
      if (exposureLast) exposurePhase += (now - exposureLast) / 1000;
      exposureLast = now;
      input.value = 3 + 1.3 * Math.sin((exposurePhase * 2 * Math.PI) / 9);
      expose();
    }
    exposureRaf = requestAnimationFrame(drift);
  };
  controls.forEach((control) =>
    ["pointerdown", "keydown"].forEach((evt) =>
      control.addEventListener(evt, () => (autoExposure = false)),
    ),
  );
  new IntersectionObserver(
    ([entry]) => {
      trayVisible = entry.isIntersecting;
      exposureLast = 0;
      if (trayVisible && !exposureRaf) exposureRaf = requestAnimationFrame(drift);
    },
    { threshold: 0.5 },
  ).observe(document.querySelector(".control-tray"));
  const exposureObserver = new IntersectionObserver(
    (entries) => {
      if (entries.some((e) => e.isIntersecting)) {
        loadExposure();
        exposureObserver.disconnect();
      }
    },
    { rootMargin: "500px" },
  );
  exposureObserver.observe(document.querySelector(".editor"));
  expose();
  paint();
})();
