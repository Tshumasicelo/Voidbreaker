package com.aspectstudios.voidbreaker;

import android.annotation.SuppressLint;
import android.app.Activity;
import android.content.MutableContextWrapper;
import android.graphics.Color;
import android.os.Bundle;
import android.util.Log;
import android.view.View;
import android.view.ViewGroup;
import android.view.WindowManager;
import android.webkit.ConsoleMessage;
import android.webkit.RenderProcessGoneDetail;
import android.webkit.WebChromeClient;
import android.webkit.WebResourceRequest;
import android.webkit.WebResourceResponse;
import android.webkit.WebSettings;
import android.webkit.WebView;
import android.webkit.WebViewClient;

import java.io.ByteArrayInputStream;
import java.io.IOException;
import java.util.Collections;
import java.util.Map;

/** Shows the game full screen. Every file comes from inside the app, so it runs without the internet. */
public class MainActivity extends Activity {
	private static final String HOME = "https://appassets.androidplatform.net/";
	private static final Map<String, String> TYPES = Map.ofEntries(
		Map.entry("html", "text/html"), Map.entry("js", "text/javascript"), Map.entry("css", "text/css"), Map.entry("json", "application/json"), Map.entry("wasm", "application/wasm"),
		Map.entry("png", "image/png"), Map.entry("jpg", "image/jpeg"), Map.entry("ogg", "audio/ogg"), Map.entry("ttf", "font/ttf"));
	private WebView web;

	@Override
	protected void onCreate(Bundle state) {
		super.onCreate(state);
		getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
		// Android builds the screen anew when the theme or the text size changes. The running game moves over, so a mission is not lost.
		Object kept = getLastNonConfigurationInstance();
		if (kept instanceof WebView) {
			web = (WebView) kept;
			((MutableContextWrapper) web.getContext()).setBaseContext(this);
			show();
			Log.i("VoidBreaker", "ready: moved to a new screen");
		} else {
			open();
		}
	}

	@Override
	@SuppressWarnings("deprecation") // Its replacement needs a library this small app does without.
	public Object onRetainNonConfigurationInstance() {
		((ViewGroup) web.getParent()).removeView(web);
		return web;
	}

	@Override
	protected void onDestroy() {
		if (!isChangingConfigurations()) web.destroy();
		super.onDestroy();
	}

	@SuppressLint("SetJavaScriptEnabled") // Only the game's own files are ever loaded.
	private void open() {
		web = new WebView(new MutableContextWrapper(this));
		web.setBackgroundColor(Color.BLACK);
		web.setOverScrollMode(View.OVER_SCROLL_NEVER);
		web.setHapticFeedbackEnabled(false);
		web.setOnLongClickListener(view -> true);
		WebSettings settings = web.getSettings();
		settings.setJavaScriptEnabled(true);
		settings.setDomStorageEnabled(true); // Holds the saved game.
		settings.setMediaPlaybackRequiresUserGesture(false);
		settings.setAllowFileAccess(false);
		settings.setAllowContentAccess(false);
		settings.setTextZoom(100); // Large system text would break the layout.
		show();
		web.loadUrl(HOME + "index.html");
	}

	private void show() {
		web.setWebViewClient(new Files());
		web.setWebChromeClient(new WebChromeClient() {
			@Override
			public boolean onConsoleMessage(ConsoleMessage message) {
				Log.println(message.messageLevel() == ConsoleMessage.MessageLevel.ERROR ? Log.ERROR : Log.INFO, "VoidBreaker", message.message() + " (" + message.sourceId() + ":" + message.lineNumber() + ")");
				return true;
			}
		});
		setContentView(web);
		hideBars();
	}

	private class Files extends WebViewClient {
		@Override
		public WebResourceResponse shouldInterceptRequest(WebView view, WebResourceRequest request) {
			String path = request.getUrl().getPath();
			String name = path == null || path.length() < 2 ? "index.html" : path.substring(1);
			if (request.getUrl().toString().startsWith(HOME)) {
				try {
					String type = TYPES.getOrDefault(name.substring(name.lastIndexOf('.') + 1), "application/octet-stream");
					return new WebResourceResponse(type, type.startsWith("text") || type.endsWith("json") ? "utf-8" : null, getAssets().open("www/" + name));
				} catch (IOException error) {
					Log.w("VoidBreaker", "No file " + name);
				}
			}
			return new WebResourceResponse("text/plain", "utf-8", 404, "Not found", Collections.emptyMap(), new ByteArrayInputStream(new byte[0]));
		}

		@Override
		public boolean shouldOverrideUrlLoading(WebView view, WebResourceRequest request) {
			return !request.getUrl().toString().startsWith(HOME);
		}

		@Override
		public boolean onRenderProcessGone(WebView view, RenderProcessGoneDetail detail) {
			// The phone ran out of memory. Start the game again: progress is saved.
			Log.e("VoidBreaker", "The game was stopped by the phone and starts again");
			view.destroy();
			open();
			return true;
		}
	}

	@SuppressWarnings("deprecation") // The newer way does not exist on Android 8 to 10.
	private void hideBars() {
		getWindow().getDecorView().setSystemUiVisibility(View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY | View.SYSTEM_UI_FLAG_FULLSCREEN | View.SYSTEM_UI_FLAG_HIDE_NAVIGATION
			| View.SYSTEM_UI_FLAG_LAYOUT_STABLE | View.SYSTEM_UI_FLAG_LAYOUT_FULLSCREEN | View.SYSTEM_UI_FLAG_LAYOUT_HIDE_NAVIGATION);
	}

	@Override
	public void onWindowFocusChanged(boolean hasFocus) {
		super.onWindowFocusChanged(hasFocus);
		if (hasFocus) hideBars();
	}

	@Override
	protected void onPause() {
		web.evaluateJavascript("globalThis.game&&game.away()", null);
		web.onPause();
		super.onPause();
	}

	@Override
	protected void onResume() {
		super.onResume();
		web.onResume();
		web.evaluateJavascript("globalThis.game&&game.wake()", null);
	}

	@Override
	@SuppressWarnings("deprecation")
	public void onBackPressed() {
		// The game pauses, goes on or goes back to the hangar. In the hangar, the app goes to the background.
		web.evaluateJavascript("globalThis.game?game.back():false", used -> { if (!"true".equals(used)) moveTaskToBack(true); });
	}
}
