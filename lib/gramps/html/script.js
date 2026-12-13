document.addEventListener('click', function(event) {
  // Manual fallback for Element.closest('a[href]')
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

    // 3. Undisplay all iframes using a standard for-loop
    var iframes = document.querySelectorAll('iframe');
    for (var i = 0; i < iframes.length; i++) {
      iframes[i].style.display = 'none';
    }

    // 4. Get the iframe (name same as link) and display that one
    var iframe = document.getElementsByName(relativeHref)[0];
    if (iframe) {
      iframe.style.display = "block";
    }

    // 5. Standard ES5 scrollTo
    window.scrollTo(0, 0);
  }
});

document.addEventListener("DOMContentLoaded", function() {
  var iframe = document.getElementsByName('introduction.html')[0];
  if (iframe) {
    iframe.style.display = "block";
  }
});

