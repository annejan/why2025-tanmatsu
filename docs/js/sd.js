// Apps and game data onto the badge's SD card, from the browser: into a folder the user picks (the card in a card
// reader; File System Access API, Chrome and Edge), or as a ZIP to unpack onto the card. The launcher lists the
// apps in /sd/apps/<slug>/ and copies one into its app memory when it starts.
import { md5 } from "./md5.js";
import { readZip, ZipWriter } from "./zip.js";

export const canWriteFolders = "showDirectoryPicker" in window;

async function fetchBytes(path, wantMd5) {
  const r = await fetch("firmware/" + path, { cache: "no-cache" });
  if (!r.ok) throw new Error(`Download of ${path} failed (${r.status})`);
  const data = new Uint8Array(await r.arrayBuffer());
  if (wantMd5 && md5(data) !== wantMd5) throw new Error(`Download of ${path} is damaged (MD5 mismatch); reload the page`);
  return data;
}

// Every file of an app's folder on the card: [path from the card's root, bytes]. ZIP extras are unpacked.
export async function appFiles(app, onStep = () => {}) {
  const dir = `apps/${app.slug}/`;
  onStep(`downloading ${app.title}`);
  const files = [[dir + app.sd.exe, await fetchBytes(app.file, app.md5)]];
  for (const f of app.sd.files) files.push([dir + f, await fetchBytes(`sd/${app.slug}/${f}`)]);
  for (const x of app.sd.extras || []) {
    onStep(`downloading ${x.file}`);
    const zip = new Blob([await fetchBytes(x.file)]);
    for (const e of await readZip(zip)) {
      files.push([x.folder + e.name, new Uint8Array(await new Response(await e.stream()).arrayBuffer())]);
    }
  }
  return files;
}

export async function pickCard() {
  const root = await window.showDirectoryPicker({ id: "why2025-sd", mode: "readwrite" });
  if (root.name.toLowerCase() === "apps") {
    throw new Error('Choose the card itself (its top folder), not the "apps" folder on it');
  }
  return root;
}

async function fileHandle(root, path) {
  const parts = path.split("/");
  let dir = root;
  for (const p of parts.slice(0, -1)) dir = await dir.getDirectoryHandle(p, { create: true });
  return dir.getFileHandle(parts[parts.length - 1], { create: true });
}

// Writes bytes or a stream to path below the card's root (folders are made; a file there is replaced).
export async function writeFile(root, path, data) {
  const w = await (await fileHandle(root, path)).createWritable();
  if (data instanceof ReadableStream) {
    await data.pipeTo(w);  // closes w
  } else {
    await w.write(data);
    await w.close();
  }
}

// Unpacks a game data package (a File the user downloaded) onto the card; checks that its paths stay inside
// the folder the package says it fills.
export async function unpackOnto(root, file, pkg, onProgress = () => {}) {
  const entries = await readZip(file);
  const total = entries.reduce((n, e) => n + e.size, 0) || 1;
  let done = 0;
  for (const e of entries) {
    if (!e.name.startsWith(pkg.folder) || e.name.split("/").includes("..")) {
      throw new Error(`${file.name} is not the package for ${pkg.title} (${e.name})`);
    }
  }
  for (const e of entries) {
    await writeFile(root, e.name, await e.stream());
    done += e.size;
    onProgress(done / total, e.name);
  }
  return entries.length;
}

// The chosen apps as one ZIP for the root of the card (browsers without folder access).
export async function appsZip(apps, onStep) {
  const zip = new ZipWriter();
  for (const app of apps) for (const [path, data] of await appFiles(app, onStep)) zip.add(path, data);
  return zip.blob();
}
