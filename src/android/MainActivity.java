package com.realscript.app;

import android.app.Activity;
import android.content.Intent;
import android.os.Bundle;
import android.webkit.JavascriptInterface;
import android.webkit.WebSettings;
import android.webkit.WebView;
import android.webkit.WebViewClient;

import org.json.JSONObject;

import java.io.ByteArrayOutputStream;
import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;
import java.io.InputStream;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.Collections;
import java.util.Comparator;
import java.util.List;

public class MainActivity extends Activity {
    private static final int PICK_FILE = 7;
    private WebView web;

    @Override
    protected void onCreate(Bundle b) {
        super.onCreate(b);
        web = new WebView(this);
        WebSettings s = web.getSettings();
        s.setJavaScriptEnabled(true);
        s.setDomStorageEnabled(true);
        s.setAllowFileAccess(true);
        web.addJavascriptInterface(new Bridge(), "RealScriptAndroid");
        web.setWebViewClient(new WebViewClient());
        web.setBackgroundColor(0xFF0E1116);
        setContentView(web);
        web.loadUrl("file:///android_asset/index.html");
    }

    private File getScriptsDir() {
        File d = new File(getExternalFilesDir(null), "scripts");
        if (!d.exists()) d.mkdirs();
        return d;
    }

    private String safeName(String name) {
        String n = name.replaceAll("[^A-Za-z0-9_\\-.]", "_");
        if (!n.endsWith(".rs")) n = n + ".rs";
        return n;
    }

    class Bridge {
        @JavascriptInterface
        public String listFiles() {
            File[] fs = getScriptsDir().listFiles();
            if (fs == null) return "";
            List<File> list = new ArrayList<File>(Arrays.asList(fs));
            Collections.sort(list, new Comparator<File>() {
                public int compare(File a, File b) { return a.getName().compareToIgnoreCase(b.getName()); }
            });
            StringBuilder sb = new StringBuilder();
            for (File f : list) {
                if (!f.getName().endsWith(".rs")) continue;
                if (sb.length() > 0) sb.append("\n");
                sb.append(f.getName());
            }
            return sb.toString();
        }

        @JavascriptInterface
        public String readFile(String name) {
            try {
                File f = new File(getScriptsDir(), safeName(name));
                if (!f.exists()) return "";
                FileInputStream in = new FileInputStream(f);
                ByteArrayOutputStream bo = new ByteArrayOutputStream();
                byte[] buf = new byte[4096];
                int n;
                while ((n = in.read(buf)) > 0) bo.write(buf, 0, n);
                in.close();
                return new String(bo.toByteArray(), "UTF-8");
            } catch (Exception e) {
                return "";
            }
        }

        @JavascriptInterface
        public String saveFile(String name, String content) {
            try {
                File f = new File(getScriptsDir(), safeName(name));
                FileOutputStream out = new FileOutputStream(f);
                out.write(content.getBytes("UTF-8"));
                out.close();
                return f.getAbsolutePath();
            } catch (Exception e) {
                return "Error: " + e.getMessage();
            }
        }

        @JavascriptInterface
        public void openPicker() {
            Intent i = new Intent(Intent.ACTION_OPEN_DOCUMENT);
            i.addCategory(Intent.CATEGORY_OPENABLE);
            i.setType("*/*");
            startActivityForResult(i, PICK_FILE);
        }

        @JavascriptInterface
        public void shareCode(String name, String content) {
            Intent i = new Intent(Intent.ACTION_SEND);
            i.setType("text/plain");
            i.putExtra(Intent.EXTRA_SUBJECT, name);
            i.putExtra(Intent.EXTRA_TEXT, content);
            startActivity(Intent.createChooser(i, "Share .rs file"));
        }
    }

    @Override
    protected void onActivityResult(int req, int res, Intent data) {
        if (req == PICK_FILE && res == RESULT_OK && data != null && data.getData() != null) {
            try {
                InputStream in = getContentResolver().openInputStream(data.getData());
                ByteArrayOutputStream bo = new ByteArrayOutputStream();
                byte[] buf = new byte[4096];
                int n;
                while ((n = in.read(buf)) > 0) bo.write(buf, 0, n);
                in.close();
                final String text = new String(bo.toByteArray(), "UTF-8");
                String path = data.getData().getLastPathSegment();
                String name = "picked.rs";
                if (path != null) {
                    int k = path.lastIndexOf('/');
                    if (k >= 0) path = path.substring(k + 1);
                    if (path.length() > 0) name = path;
                }
                final String js = "window.onPickedFile(" + JSONObject.quote(text) + "," + JSONObject.quote(name) + ")";
                runOnUiThread(new Runnable() {
                    public void run() { web.evaluateJavascript(js, null); }
                });
            } catch (Exception e) {
                // ignore bad files
            }
        }
        super.onActivityResult(req, res, data);
    }
}
