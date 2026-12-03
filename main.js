// Keep anchor targets clear of the navigation, including when its links wrap.
const topnav = document.getElementById("topnav");

if (topnav) {
  const updateNavHeight = () => {
    document.documentElement.style.setProperty("--nav-height", `${topnav.offsetHeight}px`);
  };

  updateNavHeight();
  if (typeof ResizeObserver !== "undefined") {
    new ResizeObserver(updateNavHeight).observe(topnav);
  } else {
    window.addEventListener("resize", updateNavHeight);
  }
}

function openInstallationOption(hash) {
  let id;
  try {
    id = decodeURIComponent(hash.slice(1));
  } catch {
    return null;
  }
  const target = document.getElementById(id);
  const option = target && target.closest("details.installation-option");
  if (!option) return null;
  option.open = true;
  return target;
}

function revealInstallationOption() {
  const target = openInstallationOption(window.location.hash);
  if (target) target.scrollIntoView({ block: "start" });
}

// Open linked options, including an initial deep link or a repeated click on the same anchor.
document.addEventListener("click", (event) => {
  const link = event.target.closest && event.target.closest('a[href^="#"]');
  if (link) openInstallationOption(link.hash);
});
window.addEventListener("hashchange", revealInstallationOption);
revealInstallationOption();

// Authoring prompts identify shell input; output and application commands are excluded.
function shellCommands(text) {
  const commands = [];
  let continuation = false;

  for (const sourceLine of text.replace(/\u00a0/g, " ").split(/\r?\n/)) {
    const line = sourceLine.trim();
    if (!line) continue;

    if (/^\$\s+/.test(line)) {
      const command = line.replace(/^\$\s+/, "");
      commands.push(command);
      continuation = command.endsWith("\\");
    } else if (continuation) {
      commands.push(line);
      continuation = line.endsWith("\\");
    }
  }

  return commands.join("\n");
}

function geant4Commands(text) {
  return text.replace(/\u00a0/g, " ").split(/\r?\n/)
    .map((line) => line.trim().replace(/^(?:PreInit|Init|Idle|GeomClosed|EventProc|Quit|Abort)>\s*/, ""))
    .filter(Boolean).join("\n");
}

function copyWithSelection(text) {
  const field = document.createElement("textarea");
  field.value = text;
  field.className = "clipboard-buffer";
  field.setAttribute("readonly", "");
  document.body.append(field);
  field.select();

  try {
    if (!document.execCommand("copy")) throw new Error("Clipboard copy was rejected");
  } finally {
    field.remove();
  }
}

for (const block of document.querySelectorAll("codeblock, pre, .UIcommand")) {
  const isGeant4 = block.classList.contains("UIcommand");
  const content = block.cloneNode(true);
  for (const br of content.querySelectorAll("br")) br.replaceWith("\n");
  const commands = isGeant4 ? geant4Commands(content.textContent) : shellCommands(content.textContent);
  if (!commands) continue;

  // Hide authoring shell prompts in the displayed commands.
  if (!isGeant4) {
    const walker = document.createTreeWalker(block, NodeFilter.SHOW_TEXT);
    while (walker.nextNode()) {
      walker.currentNode.nodeValue = walker.currentNode.nodeValue.replace(/(^|\n)([\t ]*)\$[\t ]+/g, "$1$2");
    }
  }

  const wrapper = document.createElement("div");
  wrapper.className = isGeant4 ? "command-example geant4-example" : "command-example";
  const button = document.createElement("button");
  button.type = "button";
  button.className = "copy-commands";
  button.textContent = "Copy commands";
  button.setAttribute("aria-live", "polite");
  button.title = isGeant4
    ? "Copy Geant4 commands without prompts" : "Copy shell commands without prompts or output";
  block.before(wrapper);
  wrapper.append(button, block);

  let resetTimer;
  button.addEventListener("click", async () => {
    clearTimeout(resetTimer);
    button.disabled = true;
    try {
      if (navigator.clipboard && navigator.clipboard.writeText) {
        try {
          await navigator.clipboard.writeText(commands);
        } catch {
          copyWithSelection(commands);
        }
      } else {
        copyWithSelection(commands);
      }
      button.textContent = "Copied!";
    } catch {
      button.textContent = "Copy failed";
    } finally {
      button.disabled = false;
      button.focus({ preventScroll: true });
      resetTimer = setTimeout(() => { button.textContent = "Copy commands"; }, 2000);
    }
  });
}
