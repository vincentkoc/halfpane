(() => {
  const known = ["zh-CN", "ja", "ko", "es", "fr", "de", "ru"];
  const traditional = /^zh\b.*(hant|tw|hk|mo)/i;
  let want = null;
  try {
    want = localStorage.getItem("lang");
  } catch {}
  for (const tag of want ? [] : navigator.languages) {
    if (/^en\b/i.test(tag)) return;
    if (traditional.test(tag)) continue;
    want = known.find((k) => k.slice(0, 2) === tag.slice(0, 2).toLowerCase());
    if (want) break;
  }
  if (known.includes(want)) location.replace(`${want}/${location.search}${location.hash}`);
})();
