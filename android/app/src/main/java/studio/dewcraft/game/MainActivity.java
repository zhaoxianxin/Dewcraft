package studio.dewcraft.game;

import android.content.Context;
import android.graphics.Bitmap;
import android.graphics.BitmapFactory;
import android.graphics.Canvas;
import android.graphics.Paint;
import android.graphics.RectF;
import android.graphics.Typeface;
import android.view.View;
import android.widget.FrameLayout;
import java.io.IOException;
import java.io.InputStream;
import org.cocos2dx.lib.Cocos2dxActivity;

public final class MainActivity extends Cocos2dxActivity {
    // A new Activity may reuse the existing Cocos scene in this process.
    private static boolean gameReady;
    private View launchCover;

    @Override public void init() {
        super.init();
        getWindow().setBackgroundDrawable(null);
        if (gameReady) return;
        launchCover = new LaunchCover(this);
        mFrameLayout.addView(launchCover, FrameLayout.LayoutParams.MATCH_PARENT,
                FrameLayout.LayoutParams.MATCH_PARENT);
    }

    // Called once by the game thread after the first frame has been submitted.
    public static void onGameReady() {
        Context context = Cocos2dxActivity.getContext();
        if (!(context instanceof MainActivity)) return;
        MainActivity activity = (MainActivity) context;
        activity.runOnUiThread(() -> {
            gameReady = true;
            View cover = activity.launchCover;
            if (cover == null || activity.isDestroyed()) return;
            activity.launchCover = null;
            cover.animate().alpha(0f).setDuration(160)
                    .withEndAction(() -> activity.mFrameLayout.removeView(cover)).start();
        });
    }

    private static final class LaunchCover extends View {
        private final Paint paint = new Paint(Paint.ANTI_ALIAS_FLAG | Paint.FILTER_BITMAP_FLAG);
        private final RectF bounds = new RectF();
        private final Bitmap forest, emblem;

        LaunchCover(Context context) {
            super(context);
            setBackgroundColor(0xff07252b);
            Bitmap background = null;
            try (InputStream stream = context.getAssets().open("ravine.png")) {
                background = BitmapFactory.decodeStream(stream);
            } catch (IOException ignored) {
                // The teal backdrop keeps the title legible if this asset is unavailable.
            }
            forest = background;
            emblem = BitmapFactory.decodeResource(getResources(), R.drawable.dew_emblem);
            paint.setTextAlign(Paint.Align.CENTER);
            paint.setTypeface(Typeface.create("sans-serif-medium", Typeface.NORMAL));
        }

        @Override protected void onDraw(Canvas canvas) {
            float w = getWidth(), h = getHeight(), unit = w / 400f;
            if (forest != null) {
                float scale = Math.max(w / forest.getWidth(), h / forest.getHeight());
                float x = (w - forest.getWidth() * scale) / 2;
                float y = (h - forest.getHeight() * scale) / 2;
                bounds.set(x, y, w - x, h - y);
                canvas.drawBitmap(forest, null, bounds, paint);
            }
            // Keep the badge and both baselines aligned with Game::home().
            float top = (h > 790 * unit ? 52 : 24) * unit;
            float bottom = h - 22 * unit;
            float center = (top + bottom) / 2;
            float k = Math.min(unit, (bottom - top) / 645f);
            float cy = center - 161 * k, r = 92 * k;
            bounds.set(w / 2 - r, cy - r, w / 2 + r, cy + r);
            canvas.drawBitmap(emblem, null, bounds, paint);
            title(canvas, "滴 答 工 坊", center - 27 * k, 42 * k, 0xfffff6d8);
            title(canvas, "D E W C R A F T", center + 15 * k, 14 * k, 0xffffd68a);
        }

        private void title(Canvas canvas, String text, float y, float size, int color) {
            paint.setColor(color);
            paint.setTextSize(size);
            canvas.drawText(text, getWidth() / 2f, y - (paint.ascent() + paint.descent()) / 2, paint);
        }
    }
}
