package studio.wolf.wolfgrid2;

import android.app.Activity;
import android.app.WallpaperManager;
import android.content.ComponentName;
import android.app.ActivityManager;
import android.content.Intent;
import android.content.IntentFilter;
import android.content.pm.PackageManager;
import android.net.TrafficStats;
import android.os.Bundle;
import android.os.Handler;
import android.os.HandlerThread;
import android.os.SystemClock;
import android.webkit.ValueCallback;
import android.webkit.WebSettings;
import android.webkit.WebView;
import android.webkit.WebViewClient;
import java.io.File;
import java.lang.reflect.Method;
import java.util.ArrayList;
import java.util.Collections;
import java.util.Comparator;
import java.util.List;

// Reflection here only targets public APIs added after the minimal build jar.
public final class MainActivity extends Activity {
    static final String PAGE="file:///android_asset/index.html";
    private WebView web;
    private Handler worker;
    private final HandlerThread sampler=new HandlerThread("Device pulse");
    private volatile int epoch;
    private boolean ready,visible;
    private Method evaluate;
    private long rx=-1,tx=-1,previousTime,appTime;
    private String appData=",apps:[],access:'off'";
    private int lastEpoch=-1;

    @Override public void onCreate(Bundle state){
        super.onCreate(state);
        web=new WebView(this);
        web.setBackgroundColor(0xff060b1c);
        WebSettings cfg=web.getSettings();
        cfg.setJavaScriptEnabled(true);
        cfg.setAllowFileAccess(false);
        cfg.setAllowContentAccess(false);
        cfg.setAllowFileAccessFromFileURLs(false);
        cfg.setAllowUniversalAccessFromFileURLs(false);
        cfg.setBlockNetworkLoads(true);
        cfg.setCacheMode(WebSettings.LOAD_NO_CACHE);
        try{evaluate=WebView.class.getMethod("evaluateJavascript",String.class,ValueCallback.class);}
        catch(Exception ignored){}
        web.setWebViewClient(new WebViewClient(){
            @Override public boolean shouldOverrideUrlLoading(WebView v,String url){
                if(url.matches("wolfgrid://(save|wall)/[0-3][0-2][01]{4}")){
                    String code=url.substring(url.lastIndexOf('/')+1);
                    getSharedPreferences("city",MODE_PRIVATE).edit().putString("scene",code).apply();
                    if(url.startsWith("wolfgrid://wall/")){
                        try{
                            Intent preview=new Intent(WallpaperManager.ACTION_CHANGE_LIVE_WALLPAPER);
                            preview.putExtra(WallpaperManager.EXTRA_LIVE_WALLPAPER_COMPONENT,
                                new ComponentName(MainActivity.this,CityWallpaper.class));
                            startActivity(preview);
                        }catch(Exception unsupported){
                            try{startActivity(new Intent(WallpaperManager.ACTION_LIVE_WALLPAPER_CHOOSER));}
                            catch(Exception none){js("window.noWallpaper()",null);}
                        }
                    }
                }else if("wolfgrid://usage".equals(url)||"wolfgrid://usage/".equals(url)){
                    try{startActivity(new Intent("android.settings.USAGE_ACCESS_SETTINGS"));}
                    catch(Exception unavailable){js("window.unavailable()",null);}
                }
                return true;
            }
            @Override public void onPageFinished(WebView v,String url){
                if(PAGE.equals(url)){
                    String config=getSharedPreferences("city",MODE_PRIVATE).getString("scene","011101");
                    js("window.applyScene("+Reading.quote(config)+")",null);
                    ready=true;if(visible)start();
                }
            }
        });
        setContentView(web);
        sampler.start();
        worker=new Handler(sampler.getLooper());
        web.loadUrl(PAGE);
    }
    private void js(String script,ValueCallback<String> cb){
        if(web==null)return;
        try{evaluate.invoke(web,script,cb);}
        catch(Exception unsupported){
            if(cb!=null)cb.onReceiveValue("false");
            else web.loadUrl("javascript:"+script);
        }
    }
    @Override protected void onResume(){
        super.onResume();visible=true;web.onResume();if(ready)start();
    }
    private void start(){
        final int turn=++epoch;
        worker.removeCallbacksAndMessages(null);
        worker.post(new Runnable(){
            public void run(){
                if(turn!=epoch)return;
                final String next=read(turn);
                runOnUiThread(new Runnable(){public void run(){
                    if(turn==epoch&&visible&&ready)js("window.pulse && window.pulse("+next+")",null);
                }});
                if(turn==epoch)worker.postDelayed(this,1000);
            }
        });
    }
    @Override protected void onPause(){
        visible=false;++epoch;worker.removeCallbacksAndMessages(null);web.onPause();super.onPause();
    }
    @Override protected void onDestroy(){
        ++epoch;sampler.quit();web.destroy();web=null;super.onDestroy();
    }
    @Override public void onBackPressed(){
        if(!ready){finish();return;}
        js("window.back && window.back()",new ValueCallback<String>(){
            public void onReceiveValue(String result){if(!"true".equals(result))finish();}
        });
    }
    private String read(int turn){
        long now=SystemClock.elapsedRealtime();
        if(turn!=lastEpoch){lastEpoch=turn;rx=tx=-1;appTime=0;}
        StringBuilder b=new StringBuilder("{");
        ActivityManager.MemoryInfo m=new ActivityManager.MemoryInfo();
        try{((ActivityManager)getSystemService(ACTIVITY_SERVICE)).getMemoryInfo(m);}catch(RuntimeException ignored){}
        b.append("total:").append(m.totalMem).append(",free:").append(m.availMem);
        try{
            File disk=getFilesDir();
            b.append(",disk:").append(disk.getTotalSpace()).append(",avail:").append(disk.getUsableSpace());
        }catch(RuntimeException ignored){}
        try{
            Intent bat=registerReceiver(null,new IntentFilter(Intent.ACTION_BATTERY_CHANGED));
            if(bat!=null){
                int level=bat.getIntExtra("level",-1),scale=bat.getIntExtra("scale",0);
                if(level>=0&&scale>0)b.append(",battery:").append(100.0*level/scale);
                if(bat.hasExtra("temperature"))b.append(",temp:").append(bat.getIntExtra("temperature",0)/10.0);
                b.append(",plug:").append(bat.getIntExtra("plugged",0)!=0).append(",mv:").append(bat.getIntExtra("voltage",0));
            }
        }catch(RuntimeException ignored){}
        try{
            long nextRx=TrafficStats.getTotalRxBytes(),nextTx=TrafficStats.getTotalTxBytes();
            b.append(",rx:").append(Reading.rate(rx,nextRx,now-previousTime));
            b.append(",tx:").append(Reading.rate(tx,nextTx,now-previousTime));
            rx=nextRx;tx=nextTx;previousTime=now;
        }catch(RuntimeException unavailable){rx=tx=-1;}
        if(appTime==0||now-appTime>=30000){
            appData=usage();appTime=now;
        }
        return b.append(appData).append("}").toString();
    }
    static final class Row {
        String pkg; long ms;
        Row(String pkg,long ms){this.pkg=pkg;this.ms=ms;}
    }
    private String usage(){
        try{
            Object ops=getSystemService("appops");
            int permission=(Integer)Class.forName("android.app.AppOpsManager")
              .getMethod("checkOpNoThrow",String.class,int.class,String.class)
              .invoke(ops,"android:get_usage_stats",android.os.Process.myUid(),getPackageName());
            if(permission!=0)return ",apps:[],access:'off'";
            Object manager=getSystemService("usagestats");
            long now=System.currentTimeMillis();
            // Query a very short window to select the latest Android daily bucket.
            List<?> list=(List<?>)Class.forName("android.app.usage.UsageStatsManager")
              .getMethod("queryUsageStats",int.class,long.class,long.class)
              .invoke(manager,0,now-1000L,now);
            if(list==null)return ",apps:[],access:'empty'";
            Class<?> cls=Class.forName("android.app.usage.UsageStats");
            Method duration=cls.getMethod("getTotalTimeInForeground"),name=cls.getMethod("getPackageName");
            List<Row> rows=new ArrayList<Row>();
            for(Object item:list){
                long ms=(Long)duration.invoke(item);if(ms<1000)continue;
                String pkg=(String)name.invoke(item);if(pkg!=null)rows.add(new Row(pkg,ms));
            }
            Collections.sort(rows,new Comparator<Row>(){public int compare(Row a,Row b){return Long.compare(b.ms,a.ms);}});
            StringBuilder data=new StringBuilder(",apps:[");
            PackageManager pm=getPackageManager();
            for(int i=0;i<Math.min(12,rows.size());i++){
                Row r=rows.get(i);String label=r.pkg.substring(r.pkg.lastIndexOf('.')+1);
                try{label=pm.getApplicationLabel(pm.getApplicationInfo(r.pkg,0)).toString();}
                catch(Exception hidden){}
                if(i>0)data.append(',');
                data.append('[').append(Reading.quote(label)).append(',').append(Reading.quote(r.pkg)).append(',').append(r.ms).append(']');
            }
            return data.append("],access:").append(rows.isEmpty()?"'empty'":"'on'").toString();
        }catch(Exception unavailable){return ",apps:[],access:'error'";}
    }
}
