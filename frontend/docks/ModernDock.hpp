#pragma once

#include <docks/OBSDock.hpp>

class ModernDock : public OBSDock {
	Q_OBJECT

public:
	explicit ModernDock(QWidget *parent = nullptr);
	explicit ModernDock(const QString &title, QWidget *parent = nullptr);
	virtual ~ModernDock() = default;

	void UpdateAcrylic();

protected:
	virtual void showEvent(QShowEvent *event) override;
	virtual bool event(QEvent *event) override;
	virtual bool nativeEvent(const QByteArray &eventType, void *message, qintptr *result) override;

private:
	void initModernDock();
	void applyDwmAcrylic();
};
