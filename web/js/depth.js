(() => {
  "use strict";
  const reduced = matchMedia("(prefers-reduced-motion: reduce)");
  const looks = [...document.querySelectorAll("[data-look]")],
    full = document.querySelector("#look-full-image"),
    status = document.querySelector(".look-status");
  looks.forEach((button) =>
    button.addEventListener("click", async () => {
      const next = new Image();
      next.src = `img/launch/${button.dataset.look}.webp`;
      looks.forEach((b) => (b.disabled = true));
      try {
        await next.decode();
        full.src = next.src;
        full.alt = `${button.dataset.name} applied to the Milky Way photograph`;
        document.querySelector("#look-name").textContent = button.dataset.name;
        looks.forEach((b) =>
          b.setAttribute("aria-pressed", String(b === button)),
        );
        status.hidden = true;
      } catch {
        status.hidden = false;
        status.textContent = "The image could not load. Please try again.";
      } finally {
        looks.forEach((b) => (b.disabled = false));
      }
    }),
  );
})();
