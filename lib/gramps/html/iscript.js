document.addEventListener('click', function(event) {
  var topdoc = window.top.document;

  // Manual DOM traversal fallback for Element.closest('a[href]')
  var link = event.target;
  while (link && link.nodeType === 1) {
    if (link.tagName.toLowerCase() === 'a' && link.hasAttribute('href')) {
      break;
    }
    link = link.parentNode;
  }
  if (!link || link.nodeType !== 1) {
    link = null;
  }

  if (link) {
    // 1. Stop the browser from navigating automatically
    event.preventDefault();

    // 2. Extract link information
    var relativeHref = link.getAttribute('href');
    var absoluteUrl = link.href;

    console.log("Intercepted click to: " + relativeHref);

    // 3. Undisplay all iframes
    var iframes = topdoc.querySelectorAll('iframe');
    for (var i = 0; i < iframes.length; i++) {
      iframes[i].style.display = 'none';
    }

    // 4. Get the iframe (name same as link) and display that one
    var iframe = topdoc.getElementsByName(relativeHref)[0];
    if (iframe) {
      iframe.style.display = "block";
    }

    // 5. Standard ES5 scrollTo (options objects like { behavior: 'smooth' } fail or are ignored in 5.9.2)
    window.top.scrollTo(0, 0);
  }
});
