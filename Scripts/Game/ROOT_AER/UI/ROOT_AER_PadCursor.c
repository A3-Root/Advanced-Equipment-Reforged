//! Gamepad cursor of the computer menu. Shown while the gamepad is the active input device.
//! Menu direction actions move it, MenuSelect clicks the widget under it (edit boxes enter write mode and open
//! the platform keyboard), MenuScrollVertical sends wheel steps to the widget under it.
class ROOT_AER_PadCursor
{
	protected static const float SPEED_MIN = 350;		//!< Reference units per second when movement starts
	protected static const float SPEED_MAX = 1300;		//!< Reference units per second after ACCEL_TIME
	protected static const float ACCEL_TIME = 0.8;
	protected static const float SCROLL_STEPS = 10;	//!< Wheel steps per second at full stick
	protected static const float SIZE = 14;

	protected Widget m_wParent;
	protected FrameWidget m_wCursor;
	protected float m_fX = -1;
	protected float m_fY = -1;
	protected float m_fHold;
	protected float m_fScroll;
	protected bool m_bActive;

	//------------------------------------------------------------------------------------------------
	void ROOT_AER_PadCursor(Widget parent)
	{
		GetGame().GetInputManager().AddActionListener("MenuSelect", EActionTrigger.DOWN, OnSelect);
		Attach(parent);
	}

	//------------------------------------------------------------------------------------------------
	void Destroy()
	{
		GetGame().GetInputManager().RemoveActionListener("MenuSelect", EActionTrigger.DOWN, OnSelect);
		if (m_wCursor && m_wCursor.GetParent())
			m_wCursor.RemoveFromHierarchy();

		m_wCursor = null;
		m_wParent = null;
	}

	//------------------------------------------------------------------------------------------------
	//! Creates the cursor widget on parent; call again after the parent was cleared.
	void Attach(Widget parent)
	{
		if (m_wCursor && m_wCursor.GetParent())
			m_wCursor.RemoveFromHierarchy();

		m_wParent = parent;
		if (!parent)
			return;

		m_wCursor = ROOT_AER_UI.Frame(parent, 0, 0, SIZE, SIZE, false);
		ROOT_AER_UI.Rect(m_wCursor, 0, 0, SIZE, SIZE, ROOT_AER_UI.Rgb(0, 0, 0, 0.85));
		ROOT_AER_UI.Rect(m_wCursor, 2, 2, SIZE - 4, SIZE - 4, ROOT_AER_UI.Rgb(1, 1, 1, 1));
		m_wCursor.SetZOrder(100000);
		m_wCursor.SetVisible(m_bActive);
		Place();
	}

	//------------------------------------------------------------------------------------------------
	static bool IsPadInput()
	{
		return !GetGame().GetInputManager().IsUsingMouseAndKeyboard();
	}

	//------------------------------------------------------------------------------------------------
	void Update(float tDelta)
	{
		bool active = IsPadInput();
		if (active != m_bActive)
		{
			m_bActive = active;
			if (m_wCursor)
				m_wCursor.SetVisible(active);
		}

		if (!active || !m_wCursor)
			return;

		float sw, sh;
		ROOT_AER_UI.ScreenSize(sw, sh);
		if (m_fX < 0)
		{
			m_fX = sw * 0.5;
			m_fY = sh * 0.5;
		}

		InputManager input = GetGame().GetInputManager();
		float dx = input.GetActionValue("MenuRight") - input.GetActionValue("MenuLeft");
		float dy = input.GetActionValue("MenuDown") - input.GetActionValue("MenuUp");
		if (dx != 0 || dy != 0)
		{
			m_fHold = Math.Min(m_fHold + tDelta, ACCEL_TIME);
			float speed = SPEED_MIN + (SPEED_MAX - SPEED_MIN) * (m_fHold / ACCEL_TIME);
			m_fX = Math.Clamp(m_fX + dx * speed * tDelta, 0, sw - 2);
			m_fY = Math.Clamp(m_fY + dy * speed * tDelta, 0, sh - 2);
			Place();
		}
		else
		{
			m_fHold = 0;
		}

		float scroll = input.GetActionValue("MenuScrollVertical");
		if (scroll == 0)
		{
			m_fScroll = 0;
			return;
		}

		m_fScroll += scroll * SCROLL_STEPS * tDelta;
		while (Math.AbsFloat(m_fScroll) >= 1)
		{
			int step = 1;
			if (m_fScroll < 0)
				step = -1;

			m_fScroll -= step;
			Wheel(step);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void Place()
	{
		if (!m_wCursor)
			return;

		FrameSlot.SetPos(m_wCursor, m_fX - SIZE * 0.5, m_fY - SIZE * 0.5);
		WorkspaceWidget ws = GetGame().GetWorkspace();
		GetGame().GetInputManager().GetMouseDeviceHandler().SetCursorPosition(ws.DPIScale(m_fX), ws.DPIScale(m_fY));
	}

	//------------------------------------------------------------------------------------------------
	//! Widgets under the cursor, front to back, without the cursor itself.
	protected void Trace(notnull array<Widget> hits)
	{
		if (!m_wParent || !m_wCursor)
			return;

		WorkspaceWidget ws = GetGame().GetWorkspace();
		m_wCursor.SetVisible(false);
		WidgetManager.TraceWidgets(ws.DPIScale(m_fX), ws.DPIScale(m_fY), m_wParent, hits);
		m_wCursor.SetVisible(m_bActive);
	}

	//------------------------------------------------------------------------------------------------
	protected bool BlocksCursor(Widget w)
	{
		return (w.GetFlags() & WidgetFlags.IGNORE_CURSOR) == 0;
	}

	//------------------------------------------------------------------------------------------------
	protected void OnSelect(float value = 0, EActionTrigger reason = 0)
	{
		if (!m_bActive)
			return;

		array<Widget> hits = {};
		Trace(hits);
		foreach (Widget w : hits)
		{
			EditBoxWidget edit = EditBoxWidget.Cast(w);
			if (edit)
			{
				GetGame().GetWorkspace().SetFocusedWidget(edit);
				edit.ActivateWriteMode();
				return;
			}

			MultilineEditBoxWidget multi = MultilineEditBoxWidget.Cast(w);
			if (multi)
			{
				GetGame().GetWorkspace().SetFocusedWidget(multi);
				multi.ActivateWriteMode();
				return;
			}

			ROOT_AER_WidgetHandler handler = ROOT_AER_WidgetHandler.Cast(w.FindHandler(ROOT_AER_WidgetHandler));
			if (handler)
			{
				handler.PadClick(w);
				return;
			}

			if (BlocksCursor(w))
				return;
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void Wheel(int step)
	{
		array<Widget> hits = {};
		Trace(hits);
		foreach (Widget w : hits)
		{
			ROOT_AER_WidgetHandler handler = ROOT_AER_WidgetHandler.Cast(w.FindHandler(ROOT_AER_WidgetHandler));
			if (handler && handler.PadWheel(w, step))
				return;

			ScrollLayoutWidget scroll = ScrollLayoutWidget.Cast(w);
			if (scroll)
			{
				float sx, sy;
				scroll.GetSliderPosPixels(sx, sy);
				scroll.SetSliderPosPixels(sx, sy - step * GetGame().GetWorkspace().DPIScale(40));
				return;
			}
		}
	}
}
