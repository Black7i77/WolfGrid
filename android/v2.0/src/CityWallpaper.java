package studio.wolf.wolfgrid2;

import android.service.wallpaper.WallpaperService;
import android.view.SurfaceHolder;
import android.graphics.*;
import android.os.Handler;
import android.os.HandlerThread;
import android.os.SystemClock;
import java.io.InputStream;
import java.util.Calendar;

/** Separate wallpaper surface. No WebView, sensor polling or usage data. */
public final class CityWallpaper extends WallpaperService {
    @Override public Engine onCreateEngine(){return new Skyline();}
    final class Skyline extends Engine implements Runnable {
        final HandlerThread thread=new HandlerThread("Skyline");
        final Handler frames;
        final Paint paint=new Paint(Paint.ANTI_ALIAS_FLAG|Paint.FILTER_BITMAP_FLAG);
        final Rect src=new Rect();
        final RectF dst=new RectF();
        volatile boolean visible,surface,ended;
        volatile float offset=.5f;
        final Bitmap[] pictures=new Bitmap[4];
        final String[] files={"dusk.webp","day.webp","night.webp","shadow.png"};
        String settings="";
        int light,weather;
        boolean shadow,fly,eco;
        long lastCheck=-1;
        float hour;
        Skyline(){thread.start();frames=new Handler(thread.getLooper());}
        @Override public void onVisibilityChanged(boolean showing){
            visible=showing;schedule();
        }
        @Override public void onSurfaceChanged(SurfaceHolder holder,int format,int w,int h){
            super.onSurfaceChanged(holder,format,w,h);
            surface=true;schedule();
        }
        @Override public void onSurfaceDestroyed(SurfaceHolder holder){
            surface=false;frames.removeCallbacks(this);super.onSurfaceDestroyed(holder);
        }
        @Override public void onOffsetsChanged(float x,float y,float dx,float dy,int px,int py){
            offset=Math.max(0,Math.min(1,x));
        }
        @Override public void onDestroy(){
            ended=true;frames.removeCallbacks(this);thread.quit();super.onDestroy();
        }
        void schedule(){
            frames.removeCallbacks(this);
            if(surface&&visible&&!ended)frames.post(this);
        }
        Bitmap load(int i){
            if(pictures[i]==null){
                try(InputStream in=getAssets().open(files[i])){
                    BitmapFactory.Options opts=new BitmapFactory.Options();
                    if(i==3)opts.inSampleSize=2;
                    pictures[i]=BitmapFactory.decodeStream(in,null,opts);
                }catch(Exception ignored){}
            }
            return pictures[i];
        }
        void read(long now){
            if(lastCheck>=0&&now-lastCheck<1000)return;
            lastCheck=now;
            String s=getSharedPreferences("city",MODE_PRIVATE).getString("scene","011101");
            if(!s.equals(settings)&&s.matches("[0-3][0-2][01]{4}")){
                settings=s;light=s.charAt(0)-48;weather=s.charAt(1)-48;
                shadow=s.charAt(2)=='1';fly=s.charAt(3)=='1';eco=s.charAt(4)=='1';
            }
            Calendar cal=Calendar.getInstance();
            hour=cal.get(Calendar.HOUR_OF_DAY)+cal.get(Calendar.MINUTE)/60f;
        }
        @Override public void run(){
            if(!surface||!visible||ended)return;
            long now=SystemClock.elapsedRealtime();
            read(now);
            int sky=light;
            if(sky==0)sky=hour<5||hour>=20?3:hour>=7&&hour<17?1:2;
            int index=sky==2?0:sky==1?1:2;
            Bitmap bg=load(index),pup=shadow?load(3):null;
            for(int j=0;j<3;j++)if(j!=index)pictures[j]=null;
            if(!shadow)pictures[3]=null;
            if(!surface||!visible||ended)return;
            SurfaceHolder holder=getSurfaceHolder();
            Canvas c=null;
            try{
                c=holder.lockCanvas();
                if(c!=null)draw(c,now%7200000/1000f,bg,pup);
            }catch(RuntimeException gone){}
            finally{if(c!=null)try{holder.unlockCanvasAndPost(c);}catch(RuntimeException gone){}}
            if(surface&&visible&&!ended){
                int gap=weather==0&&!shadow&&!fly?1000:eco?125:68;
                frames.removeCallbacks(this);
                frames.postDelayed(this,Math.max(15,gap-(SystemClock.elapsedRealtime()-now)));
            }
        }
        void draw(Canvas c,float t,Bitmap bg,Bitmap pup){
            float w=c.getWidth(),h=c.getHeight(),u=Math.min(w,h);
            paint.setColor(0xffffffff);
            if(bg==null)c.drawColor(0xff070d29);
            else{
                float scale=Math.max(w/bg.getWidth(),h/bg.getHeight())*1.03f;
                float bw=scale*bg.getWidth(),bh=scale*bg.getHeight();
                float x=(w-bw)*.5f+(.5f-offset)*Math.min(w*.14f,bw-w);
                dst.set(x,(h-bh)*.5f,x+bw,(h+bh)*.5f);
                c.drawBitmap(bg,null,dst,paint);
            }
            c.drawColor(weather==2?0x60090a2e:0x2103081c);
            if(fly){
                for(int i=0;i<4;i++){
                    float phase=(t*(.048f+i*.008f)+i*.37f)%1f;
                    float x=w*(phase*1.36f-.18f),y=h*(.216f+i*.119f)+.01f*u*(float)Math.sin(t+i);
                    c.save();c.translate(i%2==0?x:w-x,y);c.scale(i%2==0?u:-u,u);
                    int glow=i%2==0?0xff71feff:0xffff6393;
                    paint.setColor(glow);paint.setAlpha(130);paint.setStrokeWidth(.0025f);
                    c.drawLine(-.092f,0,-.01f,0,paint);
                    paint.setColor(0xff081736);dst.set(-.022f,-.006f,.023f,.006f);c.drawRoundRect(dst,.005f,.005f,paint);
                    paint.setColor(glow);c.drawLine(-.02f,.002f,.017f,.002f,paint);
                    paint.setColor(0xffe3fcff);c.drawCircle(.022f,0,.0036f,paint);c.restore();
                }
            }
            if(weather>0){
                float k=weather==2?1.35f:1;
                for(int layer=0;layer<3;layer++){
                    paint.setStrokeWidth(u*(.00065f+layer*.00038f));
                    paint.setColor(0xffbceaff);paint.setAlpha(54+16*layer);
                    for(int i=0;i<(weather==2?85:41);i++){
                        float v=t*(.49f+.28f*layer)*k+i*.237f;
                        float y=h*((v%1.1f)-.05f),x=w*((i*.6123f+layer*.33f+1.25f-(v%1.1f)*.16f)%1.2f-.1f);
                        c.drawLine(x,y,x-w*.0035f*k,y+h*(.009f+layer*.006f),paint);
                    }
                }
                if(weather==2){
                    float a=t%13f;
                    if(a<.85f){
                        paint.setColor(0xffbcdeff);paint.setAlpha((int)(145*Math.sin(a*3.69)));
                        paint.setStrokeWidth(u*.0018f);
                        float x=.7f*w,y=0;
                        for(int j=0;j<15;j++){
                            float xx=x+(j%3==1?.022f:-.031f)*w,yy=y+h*.019f;
                            c.drawLine(x,y,xx,yy,paint);x=xx;y=yy;
                        }
                    }
                }
            }
            if(pup!=null){
                int frame=(int)(t*5)%12;frame=frame<7?frame:0;
                src.set(frame*96,0,(frame+1)*96,104);
                float x=.75f*w,y=.754f*h,size=u*.175f;
                dst.set(x-size*.5f,y-size*1.083f,x+size*.5f,y);
                paint.setColor(0xffffffff);c.drawBitmap(pup,src,dst,paint);
            }
        }
    }
}
